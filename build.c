#ifdef __APPLE__
#  include <sys/stat.h>
#  include <unistd.h>
#elif _WIN32
#  define _CRT_SECURE_NO_WARNINGS
#  define _CRT_NONSTDC_NO_WARNINGS
#  include <direct.h>
#  include <process.h>
#else
#  error Unsupported platform
#endif

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if 1
#  define DEBUG "-O3"
#else
#  if _WIN32
#    define DEBUG "-gdwarf"
#  else
#    define DEBUG
#  endif
#endif

static int run(char ** args) {
  assert(args && args[0]);

#ifdef __APPLE__
  pid_t pid = fork();
  if (pid == 0) {
    execvp(args[0], args);
    abort();
  } else if (pid > 0) {
    int sl = 0;
    assert(0 <= waitpid(pid, &sl, 0));
    if (WIFEXITED(sl)) return WEXITSTATUS(sl);
  }
#elif _WIN32
  if (0 == _spawnvp(_P_WAIT, args[0], (const char * const *)args)) {
    return 0;
  }
#endif

  fprintf(stderr, "failed to run child process: %s\n", args[0]);
  return 1;
}
#define RUN(...) do { char * args[] = { __VA_ARGS__, 0 }; if (run(args)) return 1; } while (0)

#ifdef __APPLE__
#  define SHADER(x) RUN("xcrun", "-sdk", "macosx", "metal", "-DMETAL", "-x", "metal", x".shd.h", "-o", "out/app.app/Contents/Resources/"x".metallib");
#elif _WIN32
static char * dxc(void) {
  char * win_kit_version = getenv("WIN_KIT_VERSION");
  if (!win_kit_version) return (fprintf(stderr, "missing environment WIN_KIT_VERSION"), exit(1), NULL);

  char argv0[1024];
  snprintf(argv0, 1024,
      "c:\\Program Files (x86)\\Windows Kits\\10\\bin\\%s\\x64\\dxc.exe",
      win_kit_version);
  return strdup(argv0);
}
#define SHADER(x) \
  RUN(dxc(), "-D", "HLSL", "-T", "vs_5_0", "-E", "vs_main", x".shd.h", "-Fo", "out/"x".vert.dxil"); \
  RUN(dxc(), "-D", "HLSL", "-T", "ps_5_0", "-E", "fs_main", x".shd.h", "-Fo", "out/"x".frag.dxil");
#endif

#define CLANG(...) RUN("clang", "-Wall", DEBUG, __VA_ARGS__)

#ifdef _WIN32
#  define RC(x) RUN("llvm-rc", "/FO", "out/"x".res", x".rc");
#else
#  define RC(x)
#endif

int main() {
#ifdef __APPLE__
#define EXE(x) "out/app.app/Contents/MacOS/"x
  mkdir("out", 0777);
  mkdir("out/app.app", 0777);
  mkdir("out/app.app/Contents", 0777);
  mkdir("out/app.app/Contents/MacOS", 0777);
  mkdir("out/app.app/Contents/Resources", 0777);

  CLANG("-fmodules", "-c", "-o", "out/app.o", "app-osx.m");
#elif _WIN32
#define EXE(x) "out/"x".exe", "out/"x".res"
  mkdir("out");
  CLANG("-c", "-o", "out/app.o", "app-win.c");
#endif

  SHADER("test-battle.brd");
  SHADER("test-battle.mov");
  SHADER("test-battle.pce");
  SHADER("test-battle.sqr");

  RC("test-battle");

  CLANG("-x", "c", "-D", "FNT_IMPLEMENTATION", "-c", "-o", "out/fnt.o", "fnt.h");
  CLANG("-x", "c", "-D", "TIM_IMPLEMENTATION", "-c", "-o", "out/tim.o", "tim.h");
  CLANG("-c", "-o", "out/test-battle.o", "test-battle.c");
  CLANG("-o", EXE("test-battle"), "out/app.o", "out/fnt.o", "out/test-battle.o", "out/tim.o");
  return 0;
}

