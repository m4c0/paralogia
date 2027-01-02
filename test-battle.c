#include "fnt.h"
#include "g3d.h"
#include "tim.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "test-battle.com.shd.h"

#define MAX_PIECES 20
#define MAX_QUADS 2000
#define NIL (int2){ -1, -1 }
#define BOARD_SIZE 20

#define BOARD_CELLS (BOARD_SIZE * BOARD_SIZE)

typedef enum {
  lid_ally,
  lid_enemy,
  lid_order_number,
  lid_play_turn,
  lid_unknown,
  lid_max,
} lang_id_t;
static const char * const k_strings[lid_max][g3d_lang_max] = {
  [lid_ally] = {
    [g3d_lang_en]    = "Ally",
    [g3d_lang_pt_br] = "Aliado",
  },
  [lid_enemy] = {
    [g3d_lang_en]    = "Enemy",
    [g3d_lang_pt_br] = "Inimigo",
  },
  [lid_order_number] = {
    [g3d_lang_en]    = "Order: %d",
    [g3d_lang_pt_br] = "Ordem: %d",
  },
  [lid_play_turn] = {
    [g3d_lang_en]    = "Play Turn",
    [g3d_lang_pt_br] = "Rodar Turno",
  },
  [lid_unknown] = {
    [g3d_lang_en]    = "Unknown",
    [g3d_lang_pt_br] = "Desconhecido",
  },
};
static g3d_lang_t g_lang;

static pce_t g_pces[MAX_PIECES] = {0};
static unsigned g_pces_n;

static sqr_t g_sqrs[MAX_QUADS] = {0};
static int g_sqrn = 0;

static glb_t g_glb;
static float2 g_scr_mouse;

static float2 g_brd_trans;
static float  g_brd_scale;

static int g_gui_active = 0;
static int g_gui_hover = 0;
static int g_mouse1 = 0;

// 20x20 is a temp value. Final board might be larger
static brd_t g_board[BOARD_CELLS] = {0};
static int g_board_loaded;

static tim_t g_play_turn_tim;

static g3d_buffer_t * g_buf_brd;
static g3d_buffer_t * g_buf_glb;
static g3d_buffer_t * g_buf_pce;
static g3d_buffer_t * g_buf_sqr;

static g3d_pipeline_t * g_ppl_brd;
static g3d_pipeline_t * g_ppl_mov;
static g3d_pipeline_t * g_ppl_pce;
static g3d_pipeline_t * g_ppl_sqr;

static inline int _is_playturn(void) { return g_play_turn_tim.tv_sec; }

// static inline int abs(int n) { return n > 0 ? n : -n; }
static inline int sign(int n) { return n < 0 ? -1 : n > 0 ? 1 : 0; }

static inline float clamp(float x, float a, float b) {
  if (x < a) return a;
  if (x > b) return b;
  return x;
}

static inline int i2eq(int2 a, int2 b) {
  return a.x == b.x && a.y == b.y;
}
static inline int2 i2sub(int2 a, int2 b) {
  return (int2) { a.x - b.x, a.y - b.y };
}

static inline int xy2idx(int x, int y) {
  return x + g_glb.brd_sz.x * y;
}
static inline int p2idx(int2 p) {
  return xy2idx(p.x, p.y);
}
static inline brd_t * xy2brd(int x, int y) {
  return g_board + xy2idx(x, y);
}
static inline brd_t * p2brd(int2 p) {
  return xy2brd(p.x, p.y);
}

static inline pce_t * p2pce(int2 p) {
  for (int i = 0; i < g_pces_n; i++) {
    pce_t * pce = &g_pces[i];
    if (p.x == pce->pos.x && p.y == pce->pos.y) return pce;
  }
  return 0;
}

static int _pce_comp(const void * a, const void * b) {
  const pce_t * aa = a;
  const pce_t * bb = b;
  if (aa->order < bb->order) return -1;
  if (aa->order > bb->order) return +1;
  return 0;
}
static void _pce_remove(pce_t * o) {
  // TODO: update indices
  *o = g_pces[--g_pces_n];
  qsort(g_pces, g_pces_n, sizeof(pce_t), _pce_comp);
}
static void _update_enemies(void);
static void _run_play_turn(void) {
  if (tim_delta(&g_play_turn_tim) < 0.4) return;

  // TODO: first tick must show piece before move

  for (int i = 0; i < g_pces_n; i++) {
    pce_t * pce = &g_pces[i];

    switch (pce->kind) {
      default: break;

      case pce_k_enemy:
      case pce_k_ally: {
        int dx = sign(pce->target.x - pce->pos.x);
        int dy = sign(pce->target.y - pce->pos.y);
        if (!dx && !dy) break;

        int2 p = pce->pos;
        p.x += dx;
        p.y += dy;
        pce_t * o = p2pce(p);
        // TODO: death animation
        if (o) return _pce_remove(o);

        pce->pos = p;
        g_glb.trans.x = pce->pos.x + 0.5;
        g_glb.trans.y = pce->pos.y + 0.5;
        g_glb.scale = 2;
        tim_reset(&g_play_turn_tim);
        return;
      }
    }
  }

  g_play_turn_tim = (tim_t){0};
  _update_enemies();
}

static const char * _(lang_id_t l) {
  return k_strings[l][g_lang];
}

int g3d_init(const g3d_init_t * t) {
  g_lang = t->user_language();

  if (!(g_ppl_brd = t->new_pipeline(t->ptr, "test-battle.brd", 2, 0))) return 1;
  if (!(g_ppl_mov = t->new_pipeline(t->ptr, "test-battle.mov", 2, 0))) return 1;
  if (!(g_ppl_pce = t->new_pipeline(t->ptr, "test-battle.pce", 2, 0))) return 1;
  if (!(g_ppl_sqr = t->new_pipeline(t->ptr, "test-battle.sqr", 2, 0))) return 1;

  g_buf_glb = t->new_buffer(t->ptr, sizeof(glb_t));
  g_glb.brd_sz = (int2){ BOARD_SIZE, BOARD_SIZE };
  g_glb.mouse = NIL;
  g_glb.pick  = NIL;
  g_brd_scale = 6;
  g_brd_trans = (float2){ 3, 3 };

  g_buf_brd = t->new_buffer(t->ptr, sizeof(brd_t) * BOARD_CELLS);
  g_buf_pce = t->new_buffer(t->ptr, sizeof(pce_t) * MAX_PIECES);
  g_buf_sqr = t->new_buffer(t->ptr, sizeof(sqr_t) * MAX_QUADS);

  brd_t * brd = g_board;
  brd[21] = brd[22] = brd[23] = brd[24] = (brd_t){ brd_k_wall };
  brd[41] = brd[61] = brd[64] = (brd_t){ brd_k_wall };
  brd[65] = (brd_t){ brd_k_loot };

  g_pces[0] = (pce_t) { {1,4}, {1,4}, pce_k_ally,  1 };
  g_pces[1] = (pce_t) { {4,5}, {4,5}, pce_k_ally,  2 };
  g_pces[2] = (pce_t) { {2,2}, {2,2}, pce_k_enemy, 3 };
  g_pces_n = 3;

  _update_enemies();

  return g_ppl_brd ? 0 : 1;
}
void g3d_deinit(void) {
}

static void play_turn(void) {
  // TODO: clear UI state
  g_board_loaded = 0;
  g_glb.pick = NIL;
  g_glb.mouse = NIL;

  qsort(g_pces, g_pces_n, sizeof(pce_t), _pce_comp);

  tim_reset(&g_play_turn_tim);
}

#define HX 1.1
#define HY 0.1

static inline void _sqr_push(sqr_t s) {
  g_sqrs[g_sqrn++] = s;
}

static void _str_hover_fn(void * ptr, int x1, int y1, int x2, int y2) {
  _sqr_push((sqr_t) {
    .flags    = 0,
    .colour   = 0xffffffff,
    .from.x   = g_glb.mouse.x + HX + (double)x1 / 120.,
    .from.y   = g_glb.mouse.y + HY + (double)y1 / 120.,
    .to.x     = g_glb.mouse.x + HX + (double)x2 / 120.,
    .to.y     = g_glb.mouse.y + HY + (double)y2 / 120.,
    .radius.x = 0.02,
    .radius.y = 0.02,
  });
}

static void _sqr_hover(float w, float h) {
  float2 from = {
    g_glb.mouse.x + HX,
    g_glb.mouse.y + HY,
  };
  float2 to = { from.x + w, from.y + h };

  _sqr_push((sqr_t) {
    .from   = from,
    .to     = to,
    .colour = 0x88,
    .radius = { 0.1, 0 },
  });
  _sqr_push((sqr_t) {
    .from   = from,
    .to     = to,
    .colour = 0x667788ff,
    .radius = { 0.03, 0.03 },
  });
  _sqr_push((sqr_t) {
    .from   = from,
    .to     = to,
    .colour = 0x445566ff,
  });
}
static void _draw_str(fnt_pen_fn_t fp, float x, float y, const char * str) {
  fnt_pen_t pen = {
    .line = fp,
    .x    = x,
    .y    = y,
  };
  fnt_layout(&pen, str, -1);
}
__attribute__((format(printf, 4, 5)))
static void _draw_strf(fnt_pen_fn_t fp, float x, float y, const char * str, ...) {
  char buf[128];

  va_list va;
  va_start(va, str);
  vsnprintf(buf, sizeof(buf), str, va);
  va_end(va);

  _draw_str(fp, x, y, buf);
}

static void _str_button_fn(void * ptr, int x1, int y1, int x2, int y2) {
  _sqr_push((sqr_t) {
    .flags    = 1,
    .colour   = 0xffffffff,
    .from.x   = (double)x1 / 2.,
    .from.y   = (double)y1 / 2.,
    .to.x     = (double)x2 / 2.,
    .to.y     = (double)y2 / 2.,
    .radius.x = 1,
    .radius.y = 1,
  });
}
static int _hud(void) {
  float mx = 300 * aspect(g_glb.scr_sz.x, g_glb.scr_sz.y) * (2 * g_scr_mouse.x / g_glb.scr_sz.x - 1);
  float my = 300 * aspect(g_glb.scr_sz.y, g_glb.scr_sz.x) * (2 * g_scr_mouse.y / g_glb.scr_sz.y - 1);

  // TODO: center string and set size based on string
  float2 from = { -70, 240 };
  float2 to = { 70, 280 };

  // TODO: disable picking when UI element is active
  int hover =
    from.x < mx && mx < to.x &&
    from.y < my && my < to.y;
  g_gui_hover = hover ? 1 : 0;

  if (g_mouse1 && g_gui_hover) {
    g_gui_active = 1;
  }
  if (!g_mouse1 && g_gui_active) {
    g_gui_active = 0;
    if (g_gui_hover) play_turn();
  }

  _sqr_push((sqr_t) {
    .from   = from,
    .to     = to,
    .colour = 0x88,
    .radius = { 10, 0 },
    .flags  = 1,
  });
  _sqr_push((sqr_t) {
    .from   = from,
    .to     = to,
    .colour = hover ? g_gui_active ? 0xffffffff : 0x8899aaff : 0x667788ff,
    .radius = { 2, 2 },
    .flags  = 1,
  });
  _sqr_push((sqr_t) {
    .from   = from,
    .to     = to,
    .colour = hover ? g_gui_active ? 0x8899aaff : 0x667788ff : 0x445566ff,
    .flags  = 1,
  });

  _draw_str(_str_button_fn, -60 * 2, 270 * 2, _(lid_play_turn));
  
  return g_gui_hover != 0;
}

static const char * _pce_kind_str(pce_kind_t kind) {
  switch (kind) {
    case pce_k_ally:  return _(lid_ally);
    case pce_k_enemy: return _(lid_enemy);
    default: return _(lid_unknown);
  }
}
static int _layout_gui(void) {
  g_sqrn = 0;

  if (_is_playturn()) return 0;
  
  if (g_glb.pick.x < 0 && _hud()) return 1;

  pce_t * pce = p2pce(g_glb.mouse);
  if (pce) {
    _sqr_hover(3.2, 1.2);

    _draw_str(_str_hover_fn, 20, 60, _pce_kind_str(pce->kind));
    _draw_strf(_str_hover_fn, 20, 120, _(lid_order_number), pce->order);
  }

  // TODO: board hover (i.e. loot)
  // TODO: loot with more details as player gets closer
  // TODO: pick one random piece of loot
  
  return 0;
}

int g3d_frame(const g3d_frame_t * t) {
  if (!g_board_loaded) {
    t->load_buffer(g_buf_brd, g_board, sizeof(brd_t) * BOARD_CELLS);
    t->load_buffer(g_buf_pce, g_pces, sizeof(pce_t) * MAX_PIECES);
    g_board_loaded = 1;
  }

  g_brd_trans.x = clamp(g_brd_trans.x, 0, g_glb.brd_sz.x);
  g_brd_trans.y = clamp(g_brd_trans.y, 0, g_glb.brd_sz.y);

  if (_is_playturn()) {
    _run_play_turn();
    t->load_buffer(g_buf_pce, g_pces, sizeof(pce_t) * MAX_PIECES);
  } else {
    g_glb.scale = g_brd_scale;
    g_glb.trans = g_brd_trans;
  }

  _layout_gui();
  if (g_sqrn) t->load_buffer(g_buf_sqr, g_sqrs, sizeof(sqr_t) * MAX_QUADS);

  t->load_buffer(g_buf_glb, &g_glb, sizeof(glb_t));

  g3d_frame_render_t rnd = {
    .ptr       = t->ptr,
    .pipeline  = g_ppl_brd,
    .buffers   = (g3d_buffer_t *[]) { g_buf_glb, g_buf_brd, 0 },
    .samplers  = (g3d_sampler_t *[]) { 0 },
    .textures  = (g3d_texture_t *[]) { 0 },
    .instances = 1,
  };
  t->render(&rnd);

  rnd = (g3d_frame_render_t) {
    .ptr       = t->ptr,
    .pipeline  = g_ppl_mov,
    .buffers   = (g3d_buffer_t *[]) { g_buf_glb, g_buf_pce, 0 },
    .samplers  = (g3d_sampler_t *[]) { 0 },
    .textures  = (g3d_texture_t *[]) { 0 },
    .instances = g_pces_n,
  };
  t->render(&rnd);

  rnd = (g3d_frame_render_t) {
    .ptr       = t->ptr,
    .pipeline  = g_ppl_pce,
    .buffers   = (g3d_buffer_t *[]) { g_buf_glb, g_buf_pce, 0 },
    .samplers  = (g3d_sampler_t *[]) { 0 },
    .textures  = (g3d_texture_t *[]) { 0 },
    .instances = g_pces_n,
  };
  t->render(&rnd);

  rnd = (g3d_frame_render_t) {
    .ptr       = t->ptr,
    .pipeline  = g_ppl_sqr,
    .buffers   = (g3d_buffer_t *[]) { g_buf_glb, g_buf_sqr, 0 },
    .samplers  = (g3d_sampler_t *[]) { 0 },
    .textures  = (g3d_texture_t *[]) { 0 },
    .instances = g_sqrn,
  };
  if (g_sqrn) t->render(&rnd);

  return 0;
}

void g3d_resize(unsigned sw, unsigned sh) {
  g_glb.scr_sz = (float2){ sw, sh };
}

static inline int2 frag_scr_id(float2 p) {
  int2 res;
  res.x = (int)floor(frag_pos_x(p.x / g_glb.scr_sz.x, g_glb));
  res.y = (int)floor(frag_pos_y(p.y / g_glb.scr_sz.y, g_glb));
  if (res.x < 0 || res.x >= g_glb.brd_sz.x) res.x = res.y = -1;
  if (res.y < 0 || res.y >= g_glb.brd_sz.y) res.x = res.y = -1;
  return res;
}
static void cancel() {
  g_glb.pick = NIL;
  g_gui_hover = 0;
  g_mouse1 = 0;
}

#define EAI_MAX_DIST BOARD_CELLS
static int _eai_dist[BOARD_CELLS];
static int _eai_target[BOARD_CELLS];
static int _eai_q[BOARD_CELLS];
static int _eai_qhead;
static int _eai_qtail;
static int _eai_eorder;
static void _eai_qpush(int p) {
  int i = _eai_qtail % BOARD_CELLS;
  _eai_q[i] = p;
  _eai_qtail++;
}
static int _eai_qpop(void) {
  int i = _eai_qhead % BOARD_CELLS;
  int res = _eai_q[i];
  _eai_qhead++;
  return res;
}
static void _eai_check_dir(int i, int dx, int dy) {
  int2 p = { i % BOARD_SIZE, i / BOARD_SIZE };
  while (1) {
    p.x += dx; if (p.x < 0 || p.x >= BOARD_SIZE) return;
    p.y += dy; if (p.y < 0 || p.y >= BOARD_SIZE) return;
    if (p2brd(p)->kind != brd_k_none) return;

    // TODO: consider deaths in pathing

    for (int j = 0; j < g_pces_n; j++) {
      pce_t * pce = &g_pces[j];
      if (pce->order == _eai_eorder) continue;

      int2 pp = pce->order < _eai_eorder ? pce->target : pce->pos;
      if (p.x != pp.x || p.y != pp.y) continue;

      return;
    }

    int pi = p2idx(p);
    if (_eai_dist[pi] < EAI_MAX_DIST) continue;

    _eai_dist[pi] = _eai_dist[i] + 1;
    _eai_target[pi] = i;
    _eai_qpush(pi);
  }
}
static void _update_enemy(pce_t * e) {
  for (int i = 0; i < BOARD_CELLS; i++) {
    _eai_dist[i] = EAI_MAX_DIST;
    _eai_target[i] = -1;
    _eai_q[i] = 0;
  }

  _eai_qhead = _eai_qtail = 0;
  _eai_eorder = e->order;

  // TODO: consider "sticking" to a target
  // TODO: consider manhattan distance as tie-break
  for (int i = 0; i < g_pces_n; i++) {
    pce_t * a = &g_pces[i];
    if (a->kind != pce_k_ally) continue;

    int2 pos = a->order > e->order ? a->pos : a->target;
    int p = p2idx(pos);

    _eai_dist[p] = 0;
    _eai_qpush(p);
  }

  while (_eai_qhead != _eai_qtail) {
    int p = _eai_qpop();
    _eai_check_dir(p,  0,  1);
    _eai_check_dir(p,  0, -1);
    _eai_check_dir(p,  1,  0);
    _eai_check_dir(p, -1,  0);
  }

  int pe = p2idx(e->pos);
  if (_eai_dist[pe] == EAI_MAX_DIST) {
    e->target = e->pos;
    return;
  }

  int te = _eai_target[pe];
  e->target.x = te % BOARD_SIZE;
  e->target.y = te / BOARD_SIZE;

  for (int i = 0; i < g_pces_n; i++) {
    pce_t * a = &g_pces[i];
    if (a->kind != pce_k_ally) continue;

    int2 pos = a->order > e->order ? a->pos : a->target;
    if (i2eq(pos, e->target)) a->flags |= 1;
  }
}
static void _update_enemies(void) {
  for (int i = 0; i < g_pces_n; i++) g_pces[i].flags &= ~1;

  for (int i = 0; i < g_pces_n; i++) {
    pce_t * e = &g_pces[i];
    if (e->kind != pce_k_enemy) continue;
    _update_enemy(e);
  }
}

int _mouse_move(int x, int y) {
  float2 p = { x, y };
  g_scr_mouse = p;
  g_glb.mouse = frag_scr_id(p);

  if (_layout_gui()) {
    g_glb.mouse = NIL;
    return 1;
  }

  if (g_glb.pick.x < 0) return 0;
  if (g_glb.mouse.x < 0) return 0;

  int dx = g_glb.mouse.x - g_glb.pick.x;
  int dy = g_glb.mouse.y - g_glb.pick.y;
  int sx = sign(dx);
  int sy = sign(dy);
  if (sx && sy) {
    g_glb.mouse = NIL;
    return 0;
  }

  // TODO: consider deaths in pathing
  int valid = 1;

  pce_t * pick = p2pce(g_glb.pick);
  for (int i = 0; valid && i < g_pces_n; i++) {
    pce_t * p = &g_pces[i];
    if (pick == p) continue;
    if (p->kind == pce_k_enemy) continue;

    int2 a, b, c;
    if (pick->order < p->order) {
      a = p->pos;
      b = p->target;
      c = g_glb.mouse;
    } else {
      a = pick->pos;
      b = g_glb.mouse;
      c = p->target;
    }

    if (i2eq(a, b)) {
      valid = !i2eq(a, c);
      continue;
    }

    int2 ab = i2sub(b, a);
    int2 ac = i2sub(c, a);
    if (ab.x * ac.y != ab.y * ac.x) continue;
    
    int ab_dot_ab = ab.x * ab.x + ab.y * ab.y;
    int ab_dot_ac = ab.x * ac.x + ab.y * ac.y;
    if (ab_dot_ac < 0) continue;
    if (ab_dot_ac > ab_dot_ab) continue;

    valid = 0;
  }

  for (int d = 1; valid && d <= abs(dx + dy); d++) {
    int ix = g_glb.pick.x + d * sx;
    int iy = g_glb.pick.y + d * sy;
    brd_t * b = xy2brd(ix, iy);
    if (b->kind != brd_k_none) {
      valid = 0;
      break;
    }
  }

  if (!valid) g_glb.mouse = NIL;

  return 0;
}
void g3d_mouse_move(int x, int y) {
  if (_is_playturn()) return;

  _mouse_move(x, y);
}
void g3d_mouse_down(int x, int y) {
  if (_is_playturn()) return;

  g_mouse1 = 1;
  if (_mouse_move(x, y)) return;

  float2 p = { x, y };
  g_glb.pick = frag_scr_id(p);
  if (g_glb.pick.x < 0) return;

  pce_t * id = p2pce(g_glb.pick);
  if (id && id->kind == pce_k_ally) return g3d_mouse_move(x, y);

  g_glb.pick = NIL;
}
void g3d_mouse_up(int x, int y) {
  if (_is_playturn()) return;

  g_mouse1 = 0;
  if (_mouse_move(x, y)) return cancel();

  if (g_glb.pick.x < 0 || g_glb.mouse.x < 0) return cancel();

  pce_t * pick = p2pce(g_glb.pick);
  pick->target = g_glb.mouse;
  g_board_loaded = 0;

  _update_enemies();

  cancel();
}
void g3d_mouse_cancel(int x, int y) {
  if (_is_playturn()) return;

  cancel();
}

static void place_brd(brd_kind_t who) {
  if (g_glb.mouse.x < 0) return;

  *p2brd(g_glb.mouse) = (brd_t){ who };

  pce_t * m = p2pce(g_glb.mouse);
  if (m) _pce_remove(m);

  g_board_loaded = 0;
}
static void place_pce(pce_kind_t who) {
  if (g_glb.mouse.x < 0) return;

  *p2brd(g_glb.mouse) = (brd_t){ 0 };

  pce_t * m = p2pce(g_glb.mouse);
  if (who == pce_k_none) {
    if (m) _pce_remove(m);
  } else if (m) {
    m->target = m->pos;
    m->kind   = who;
  } else {
    int order = 1;
    for (int i = 0; i < g_pces_n; i++) {
      if (g_pces[i].order >= order) order = g_pces[i].order + 1;
    }
    g_pces[g_pces_n] = (pce_t) {
      .pos    = g_glb.mouse,
      .target = g_glb.mouse,
      .kind   = who,
      .order  = order,
    };
    g_pces_n++;
  }

  g_board_loaded = 0;
}
void g3d_key(g3d_key_t key, int down) {
  if (_is_playturn()) return;

  if (key == g3d_key_cancel) cancel();

  if (down) switch(key) {
    default: return;

    case g3d_key_action: return play_turn();

    // Keys 0~3 are temp dev hack to allow testing battles in different states.
    case g3d_key_0: {
      place_brd(brd_k_none);
      place_pce(pce_k_none);
      break;
    }
    case g3d_key_1: place_brd(brd_k_wall);  break;
    case g3d_key_2: place_pce(pce_k_ally);  break;
    case g3d_key_3: place_pce(pce_k_enemy); break;
    case g3d_key_4: place_brd(brd_k_loot);  break;
  }
  _update_enemies();
}

void g3d_scroll(float x, float y) {
  if (_is_playturn()) return;

  g_brd_trans.x = g_brd_trans.x - g_brd_scale * x / g_glb.scr_sz.x;
  g_brd_trans.y = g_brd_trans.y - g_brd_scale * y / g_glb.scr_sz.y;
}

void g3d_zoom(float z) {
  if (_is_playturn()) return;

  // TODO: zoom centered by mouse hover
  float s = g_brd_scale - z;
  g_brd_scale = clamp(s, 2, 12);
}
