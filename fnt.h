// MIT License
// 
// Copyright (c) 2026 Eduardo Costa
// 
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
// 
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
// 
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#ifndef FNT_H
#define FNT_H

// Hand-crafted font layout/painter.
// 
// All you need is a function capable of drawing lines and <math.h> (some
// platforms might require a "-lm" while linking.
//
// The layout function only emits line segments through a callback. Stroke
// width, line caps, joins, antialiasing, rasterisation, etc are entirely up
// to the caller. Please consider this whenever calculating any text metrics
// as well.
//
// Each character measures about 20 points wide and 40 points tall. Some
// larger (like 'm' being 30p wide) some narrower ('i' when end of word
// measures zero).
//
// Line height is set to 75 currently. You should expect certain characters
// (like lowercase 'g') to have a descent of 10 points.
//
// Example usage:
//
//   #define FNT_IMPLEMENTATION
//   #include "fnt.h"
//
//   #define PAGE_WIDTH 1000
//   #define PADDING 20
//
//   static void draw_line(void * data, int x1, int y1, int x2, int y2) {
//     // draw a line from (x1,y1) to (x2,y2) inclusive
//   }
//   static void * create_drawing_context_from_string(const char * str) {
//      fnt_metrics_t m;
//      fnt_metrics(&m, str, PAGE_WIDTH);
//
//      // This makes pages *up to* PAGE_WIDTH
//      int width = 2 * PADDING + m.max_x - m.min_x;
//      int height = 2 * PADDING + m.max_y - m.min_y;
//
//      void * data = allocate_drawing_context(width, height);
//
//      fnt_pen_t p;
//      fnt_pen_new(&p, &drawline, data);
//
//      p.x = PADDING - m.min_x;
//      p.y = PADDING - m.min_y;
//
//      int max_x = p.x + PAGE_WIDTH;
//      fnt_layout(&p, str, max_x);
//
//      return data;
//   }
//
// Note: this font is still under development. It currently targets Brazilian
// Portuguese characters - i.e. latin alphabet plus a handful of accented
// letters.

typedef struct fnt_metrics_s {
  int min_x, min_y;
  int max_x, max_y;
} fnt_metrics_t;

typedef void (*fnt_pen_fn_t)(void * ptr, int x1, int y1, int x2, int y2);
typedef struct fnt_pen_s {
  fnt_pen_fn_t line;
  void * ptr;

  double x;
  double y;
  int angle;
} fnt_pen_t;

/// Initializes `pen` with the line callback `fn` and user pointer `ptr`,
/// setting its position and angle to zero.
void fnt_pen_new(fnt_pen_t * pen, fnt_pen_fn_t fn, void * ptr);

/// Lays out `str` from the pen's current position, advancing the pen and
/// calling its line callback for each drawn stroke.
///
/// - Wrapping: When `max_x > 0`, text up to the next space, newline, or
///   end of string is measured before drawing. If that segment ends at or
///   past `max_x` and the pen has moved from the starting X position, the
///   pen wraps before drawing the segment; a segment that still overflows
///   after wrapping is drawn past `max_x`.
/// - Newlines: Advance Y by 75 and reset X to the starting position.
/// - Spaces: Advance the pen by 20 without invoking the line callback.
/// - Other characters: Render one glyph; unsupported input renders an
///   invalid-character glyph.
void fnt_layout(fnt_pen_t * pen, const char * str, int max_x);

/// Computes the extents of `str` laid out with the given page width,
/// zeroing `m` first and storing the minimum and maximum coordinates of
/// rendered stroke endpoints and the pen's final position.
void fnt_metrics(fnt_metrics_t * m, const char * str, int page_w);

#ifdef FNT_IMPLEMENTATION
#include <math.h>

void fnt_pen_new(fnt_pen_t * pen, fnt_pen_fn_t fn, void * ptr) {
  *pen = (fnt_pen_t) {
    .line = fn,
    .ptr  = ptr,
  };
}

static inline double fnt_d2r(double a) {
  return (a * 3.14159265358979323846) / 180.;
}
static inline void fnt_pen_m(fnt_pen_t * p, double d) {
  p->x += cos(fnt_d2r(p->angle)) * d;
  p->y += sin(fnt_d2r(p->angle)) * d;
}
static inline void fnt_pen_f(fnt_pen_t * p, double d) {
  double tx = p->x + cos(fnt_d2r(p->angle)) * d;
  double ty = p->y + sin(fnt_d2r(p->angle)) * d;
  (p->line)(p->ptr, p->x, p->y, tx, ty);
  p->x = tx;
  p->y = ty;
}
static inline void fnt_pen_r(fnt_pen_t * p, int a) {
  p->angle = (p->angle - a + 360) % 360;
}
static inline void fnt_pen_lf(fnt_pen_t * p, int d) {
  fnt_pen_r(p, 90); fnt_pen_f(p, d);
}
static inline void fnt_pen_rf(fnt_pen_t * p, int d) {
  fnt_pen_r(p, -90); fnt_pen_f(p, d);
}
static inline void fnt_pen_lm(fnt_pen_t * p, int d) {
  fnt_pen_r(p, 90); fnt_pen_m(p, d);
}
static inline void fnt_pen_rm(fnt_pen_t * p, int d) {
  fnt_pen_r(p, -90); fnt_pen_m(p, d);
}

#define F(x)  fnt_pen_f(p, x)
#define LF(x) fnt_pen_lf(p, x)
#define LM(x) fnt_pen_lm(p, x)
#define M(x)  fnt_pen_m(p, x)
#define R(x)  fnt_pen_r(p, x)
#define RF(x) fnt_pen_rf(p, x)
#define RM(x) fnt_pen_rm(p, x)

static void fnt_space(fnt_pen_t * p) {
  fnt_pen_m(p, 20);
}

static void fnt_invalid(fnt_pen_t * p) {
  F(10); LF(10); LF(10); LF(10); LM(20);
}

static void fnt_period(fnt_pen_t * p) {
  fnt_pen_f(p, 0);
  fnt_pen_m(p, 10);
}

static void fnt_comma(fnt_pen_t * p) {
  fnt_pen_m(p,  5);
  fnt_pen_r(p, -90); fnt_pen_f(p, 10);
  fnt_pen_r(p, -90); fnt_pen_f(p,  5);
  fnt_pen_r(p, -90); fnt_pen_m(p, 10);
  fnt_pen_r(p, -90); fnt_pen_m(p, 15);
}

static void fnt_0(fnt_pen_t * p) {
  fnt_pen_f(p, 20);
  fnt_pen_r(p, 90); fnt_pen_f(p, 40);
  fnt_pen_r(p, 90); fnt_pen_f(p, 20);
  fnt_pen_r(p, 90); fnt_pen_f(p, 40);
  fnt_pen_r(p, 90); fnt_pen_m(p, 10);
  fnt_pen_r(p, 90); fnt_pen_m(p, 20);
  fnt_pen_f(p, 0);

  fnt_pen_m(p, -20);
  fnt_pen_r(p, -90); fnt_pen_m(p, 20);
}
static void fnt_1(fnt_pen_t * p) {
  fnt_pen_m(p, 10); fnt_pen_r(p, 90);
  fnt_pen_f(p, 40); fnt_pen_r(p, 90);
  fnt_pen_f(p, 10);

  fnt_pen_r(p, 90); fnt_pen_m(p, 40);
  fnt_pen_r(p, 90); fnt_pen_m(p, 20);
}
static void fnt_2(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, 40);
  fnt_pen_r(p, -90); fnt_pen_f(p, 15);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 15);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 15);
  fnt_pen_m(p,  10);
}
static void fnt_3(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, 40);
  fnt_pen_r(p, -90); fnt_pen_f(p, 15);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 10);
  fnt_pen_m(p, -10);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, -15);
  fnt_pen_m(p,  25);
}
static void fnt_4(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, 35);
  fnt_pen_f(p, -15);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_m(p,  -5);
  fnt_pen_r(p,  90); fnt_pen_m(p, 20);
  fnt_pen_f(p, -40);
  fnt_pen_r(p, -90); fnt_pen_m(p, 15);
}
static void fnt_5(fnt_pen_t * p) {
  fnt_pen_f(p,  15);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 15);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 15);
  fnt_pen_r(p, -90); fnt_pen_m(p, 40);
  fnt_pen_r(p,  90); fnt_pen_m(p, 10);
}
static void fnt_6(fnt_pen_t * p) {
  fnt_pen_m(p, 20);
  fnt_pen_r(p, 90); fnt_pen_m(p, 40);
  fnt_pen_r(p, 90); fnt_pen_f(p, 20);
  fnt_pen_r(p, 90); fnt_pen_f(p, 40);
  fnt_pen_r(p, 90); fnt_pen_f(p, 20);
  fnt_pen_r(p, 90); fnt_pen_f(p, 20);
  fnt_pen_r(p, 90); fnt_pen_f(p, 20);
  fnt_pen_r(p, 90); fnt_pen_m(p, 20);
  fnt_pen_r(p, 90); fnt_pen_m(p, 30);
}
static void fnt_7(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, 40);
  fnt_pen_r(p, -90); fnt_pen_f(p, 15);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_m(p, -5);
  fnt_pen_f(p,  10);
  fnt_pen_m(p,  -5);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_m(p, 14);
}
static void fnt_8(fnt_pen_t * p) {
  fnt_pen_f(p,  20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_m(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_m(p, 30);
}
static void fnt_9(fnt_pen_t * p) {
  fnt_pen_f(p,  20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 40);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_m(p, 20);
  fnt_pen_r(p,  90); fnt_pen_m(p, 10);
}

static void fnt_colon(fnt_pen_t * p) {
  F(3); LF(3); LF(3); LF(3);
  M(-20);
  LF(3); LF(3); LF(3); LF(3);
  M(20); LM(10);
}
static void fnt_eq(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, 15);
  fnt_pen_r(p, -90); fnt_pen_f(p, 15);
  fnt_pen_r(p,  90); fnt_pen_m(p, 10);
  fnt_pen_r(p,  90); fnt_pen_f(p, 15);
  fnt_pen_r(p,  90); fnt_pen_m(p, 25);
  fnt_pen_r(p,  90); fnt_pen_m(p, 25);
}

static void fnt_a_uc(fnt_pen_t * p) {
  LF(40); RF(20); RF(40); M(-20); RF(20); LM(20); LM(30);
}
static void fnt_b_uc(fnt_pen_t * p) {
  LF(40); RF(15); RF(20); LM(-15);
  F(20); RF(20); LF(-20); M(30);
}
static void fnt_c_uc(fnt_pen_t * p) {
  LM(40); RM(15);
  F(-15); RF(40); LF(15); M(10);
}
static void fnt_d_uc(fnt_pen_t * p) {
  M(5); LF(40); RM(-5);
  F(25); RF(40); LF(-25); M(35);
}
static void fnt_e_uc(fnt_pen_t * p) {
  LF(40); RF(20); M(-20); RM(20); LF(15); M(-15); RM(20); LF(20); M(10);
}
static void fnt_f_uc(fnt_pen_t * p) {
  LF(40); RF(20); M(-20);
  RM(20); LF(15); M(-15);
  RM(20); LM(30);
}
static void fnt_g_uc(fnt_pen_t * p) {
  LM(40); RM(20);
  F(-20); RF(40); LF(20); LF(20); RF(-10);
  RM(20); LM(20);
}
static void fnt_h_uc(fnt_pen_t * p) {
  LF(40); M(-20); RF(20); LM(20); F(-40); RM(10);
}
static void fnt_i_uc(fnt_pen_t * p) {
  F(10); M(-5); LF(40); RM(-5); F(10); RM(40); LM(10);
}
static void fnt_j_uc(fnt_pen_t * p) {
  LM(10); F(-10); RF(20); LF(40); M(-40); RM(10);
}
static void fnt_k_uc(fnt_pen_t * p) {
  LF(40); M(-20);
  RF(15); LF(20); M(-20);
  RF(5); RF(20); LM(10);
}
static void fnt_l_uc(fnt_pen_t * p) {
  LF(40); M(-40); RF(15); M(10);
}
static void fnt_m_uc(fnt_pen_t * p) {
  LF(40); RF(15);
  RF(40); M(-40);
  LF(15); RF(40); LM(10);
}
static void fnt_n_uc(fnt_pen_t * p) {
  LF(40); RF(20); RF(40); LM(10);
}
static void fnt_o_uc(fnt_pen_t * p) {
  F(20); LF(40); LF(20); LF(40); LM(30);
}
static void fnt_p_uc(fnt_pen_t * p) {
  LF(40); RF(20); RF(20); RF(20); LM(20); LM(30);
}
static void fnt_q_uc(fnt_pen_t * p) {
  F(20); LF(40); LF(20); LF(40);
  LM(15); LF(5); F(-10); M(5); RM(15);
}
static void fnt_r_uc(fnt_pen_t * p) {
  LF(40); RF(20); RF(20); LF(-20); M(10);
  R(-63); F(22.36068); R(63); M(10);
}
static void fnt_s_uc(fnt_pen_t * p) {
  F(15); LF(20); LF(15); RF(20); RF(15);
  RM(40); LM(10);
}
static void fnt_t_uc(fnt_pen_t * p) {
  LM(35); M(5); RF(20); RM(5);
  M(35); RM(10); RF(40);
  M(-40); RM(20);
  // TODO: kern T differently if followed by lowercase
}
static void fnt_u_uc(fnt_pen_t * p) {
  LM(40); F(-40); RF(20); LF(40); M(-40); RM(10);
}
static void fnt_v_uc(fnt_pen_t * p) {
  LM(40); RF(5); RF(40); LF(20); LF(40);
  M(-40); RM(10);
}
static void fnt_w_uc(fnt_pen_t * p) {
  LM(40); F(-40); RF(15);
  LF(30); M(-30);
  RF(15); LF(40);
  M(-40);
  RM(10);
}
static void fnt_x_uc(fnt_pen_t * p) {
  R(63); F(44.89);
  R(-63); M(-20);
  R(-63); F(44.89);
  R(63); M(10);
}
static void fnt_y_uc(fnt_pen_t * p) {
  LM(40); F(-20); RF(20); LF(20);
  LM(10); LM(20); F(20); LM(20);
}
static void fnt_z_uc(fnt_pen_t * p) {
  LM(40); RF(15); 
  R(69); F(-42.72); R(-69);
  F(15); M(10);
}

static void fnt_a(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, 30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_m(p, 20);
  fnt_pen_r(p,  90); fnt_pen_m(p, 10);
}
static void fnt_b(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 40);
  fnt_pen_m(p, -40);
  fnt_pen_r(p, -90); fnt_pen_m(p, 30);
}
static void fnt_c(fnt_pen_t * p) {
  fnt_pen_f(p,  15);
  fnt_pen_m(p, -15);
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 15);
  fnt_pen_r(p, -90); fnt_pen_m(p, 30);
  fnt_pen_r(p,  90); fnt_pen_m(p, 10);
}
static void fnt_d(fnt_pen_t * p) {
  fnt_pen_m(p,  20);
  fnt_pen_r(p,  90); fnt_pen_m(p, 30);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 40);
  fnt_pen_m(p, -40);
  fnt_pen_r(p, -90); fnt_pen_m(p, 10);
}
static void fnt_e(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, 10);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_m(p,  10);
}
static void fnt_f(fnt_pen_t * p) {
  fnt_pen_m(p,  -5);
  fnt_pen_f(p,  15);
  fnt_pen_r(p,  90); fnt_pen_m(p, 30);
  fnt_pen_r(p,  90); fnt_pen_f(p, 10);
  fnt_pen_r(p,  90); fnt_pen_f(p, 40);
  fnt_pen_m(p, -10);
  fnt_pen_r(p,  90); fnt_pen_m(p, 20);
}
static void fnt_g(fnt_pen_t * p) {
  fnt_pen_m(p,  20);
  fnt_pen_f(p, -20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 40);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_m(p, 10);
  fnt_pen_r(p, -90); fnt_pen_m(p, 30);
}
static void fnt_h(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_f(p, 40);
  fnt_pen_m(p, -10);
  fnt_pen_r(p, -90); fnt_pen_f(p, 15);
  fnt_pen_r(p, -90); fnt_pen_f(p, 30);
  fnt_pen_r(p,  90); fnt_pen_m(p, 10);
}
static void fnt_i(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_m(p,  10);
  fnt_pen_f(p,   0);
  fnt_pen_m(p, -40);
  fnt_pen_r(p, -90); fnt_pen_f(p, 5);
  fnt_pen_m(p,  10);
}
static void fnt_i_accent(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_m(p, -30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 5);
  fnt_pen_m(p,  10);
}
static void fnt_i_eow(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_m(p,  10);
  fnt_pen_f(p,   0);
  fnt_pen_m(p, -40);
  fnt_pen_r(p, -90); fnt_pen_m(p,  10);
}
static void fnt_j(fnt_pen_t * p) {
  fnt_pen_r(p,  90);
  fnt_pen_m(p,  40);
  fnt_pen_f(p,   0);
  fnt_pen_m(p, -10);
  fnt_pen_f(p, -40);
  fnt_pen_r(p,  90); fnt_pen_f(p,  5);
  fnt_pen_r(p, -90); fnt_pen_m(p, 10);
  fnt_pen_r(p, -90); fnt_pen_m(p, 15);
}
static void fnt_k(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_f(p, 40);
  fnt_pen_m(p, -20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 15);
  fnt_pen_r(p,  90); fnt_pen_f(p, 10);
  fnt_pen_m(p, -10);
  fnt_pen_r(p, -90); fnt_pen_f(p,  5);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_m(p, 10);
}
static void fnt_l(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, 40);
  fnt_pen_f(p, -40);
  fnt_pen_r(p, -90); fnt_pen_f(p, 5);
  fnt_pen_m(p,  10);
}
static void fnt_l_eow(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, 40);
  fnt_pen_f(p, -40);
  fnt_pen_r(p, -90); fnt_pen_m(p, 10);
}
static void fnt_m(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 15);
  fnt_pen_r(p, -90); fnt_pen_f(p, 30);
  fnt_pen_m(p, -30);
  fnt_pen_r(p,  90); fnt_pen_f(p, 15);
  fnt_pen_r(p, -90); fnt_pen_f(p, 30);
  fnt_pen_r(p,  90); fnt_pen_m(p, 10);
}
static void fnt_n(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 30);
  fnt_pen_r(p,  90); fnt_pen_m(p, 10);
}
static void fnt_p(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, -10);
  fnt_pen_f(p,  40);
  fnt_pen_r(p, -90); fnt_pen_f(p,  20);
  fnt_pen_r(p, -90); fnt_pen_f(p,  30);
  fnt_pen_r(p,  90); fnt_pen_f(p, -20);
  fnt_pen_m(p, 30);
}
static void fnt_o(fnt_pen_t * p) {
  fnt_pen_f(p, 20);
  fnt_pen_r(p, 90); fnt_pen_f(p, 30);
  fnt_pen_r(p, 90); fnt_pen_f(p, 20);
  fnt_pen_r(p, 90); fnt_pen_f(p, 30);
  fnt_pen_r(p, 90); fnt_pen_m(p, 30);
}
static void fnt_q(fnt_pen_t * p) {
  fnt_pen_m(p, 20);
  fnt_pen_r(p, 90); fnt_pen_m(p, -10);
  fnt_pen_f(p, 40);
  fnt_pen_r(p, 90); fnt_pen_f(p,  20);
  fnt_pen_r(p, 90); fnt_pen_f(p,  30);
  fnt_pen_r(p, 90); fnt_pen_f(p,  20);
  fnt_pen_m(p, 10);
}
static void fnt_r(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_f(p, 35);
  fnt_pen_m(p,  -5);
  fnt_pen_r(p, -90); fnt_pen_f(p, 15);
  fnt_pen_r(p, -90); fnt_pen_f(p,  5);
  fnt_pen_m(p,  25);
  fnt_pen_r(p,  90); fnt_pen_m(p, 10);
}
static void fnt_s(fnt_pen_t * p) {
  fnt_pen_f(p,  20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_f(p, 10);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_m(p, 30);
  fnt_pen_r(p,  90); fnt_pen_m(p, 10);
}
static void fnt_t(fnt_pen_t * p) {
  fnt_pen_f(p,  15);
  fnt_pen_m(p, -15);
  fnt_pen_r(p,  90); fnt_pen_f(p, 40);
  fnt_pen_m(p, -10);
  fnt_pen_r(p, -90); fnt_pen_f(p, 10);
  fnt_pen_m(p,  15);
  fnt_pen_r(p, -90); fnt_pen_m(p, 30);
  fnt_pen_r(p, 90);
}
static void fnt_u(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, 30);
  fnt_pen_f(p, -30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_m(p, -30);
  fnt_pen_r(p, -90); fnt_pen_m(p, 10);
}
static void fnt_v(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, 30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 5);
  fnt_pen_r(p, -90); fnt_pen_f(p, 30);
  fnt_pen_r(p,  90); fnt_pen_f(p, 15);
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_m(p, -30);
  fnt_pen_r(p, -90); fnt_pen_m(p, 10);
}
static void fnt_w(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, 30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 5);
  fnt_pen_r(p, -90); fnt_pen_f(p, 30);
  fnt_pen_r(p,  90); fnt_pen_f(p, 15);
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_m(p, -30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 15);
  fnt_pen_r(p,  90); fnt_pen_f(p, 30);
  fnt_pen_m(p, -30);
  fnt_pen_r(p, -90); fnt_pen_m(p, 10);
}
static void fnt_x(fnt_pen_t * p) {
  fnt_pen_r(p,   90); fnt_pen_m(p, 30);
  fnt_pen_r(p, -146); fnt_pen_f(p, 36);
  fnt_pen_r(p,  146); fnt_pen_m(p, 30);
  fnt_pen_r(p,  146); fnt_pen_f(p, 36);
  fnt_pen_r(p,  124); fnt_pen_m(p, 30);
}
static void fnt_y(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_m(p, 30);
  fnt_pen_f(p, -30);
  fnt_pen_r(p, -90); fnt_pen_f(p, 20);
  fnt_pen_r(p,  90); fnt_pen_m(p, 30);
  fnt_pen_f(p, -40);
  fnt_pen_r(p,  90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -90); fnt_pen_m(p, 10);
  fnt_pen_r(p, -90); fnt_pen_m(p, 30);
}
static void fnt_z(fnt_pen_t * p) {
  fnt_pen_r(p,   90); fnt_pen_m(p, 30);
  fnt_pen_r(p,  -90); fnt_pen_f(p, 20);
  fnt_pen_r(p, -124); fnt_pen_f(p, 36);
  fnt_pen_r(p,  124); fnt_pen_f(p, 20);
  fnt_pen_m(p,   10);
}

static void fnt_c_cedil_uc(fnt_pen_t * p) {
  fnt_c_uc(p);
  fnt_pen_m(p, -20);
  fnt_comma(p);
  fnt_pen_m(p, 5);
}
static void fnt_c_cedil(fnt_pen_t * p) {
  fnt_c(p);
  fnt_pen_m(p, -20);
  fnt_comma(p);
  fnt_pen_m(p, 5);
}

static void fnt_comp_in(fnt_pen_t * p, int h) {
  fnt_pen_m(p, -30);
  fnt_pen_r(p,  90); fnt_pen_m(p, h);
  fnt_pen_r(p, -90);
}
static void fnt_comp_out(fnt_pen_t * p, int h) {
  fnt_pen_r(p, -90); fnt_pen_m(p, h);
  fnt_pen_r(p,  90);
}
#define FNT_COMP(p, k, c, n, h) do {   \
  k(p);                                \
  fnt_comp_in(p, h);                   \
  fnt_pen_m(p, n);                     \
  c(p);                                \
  fnt_pen_m(p, -n);                    \
  fnt_comp_out(p, h);                  \
} while (0)

static void fnt_acute(fnt_pen_t * p) {
  fnt_pen_m(p,   5);
  fnt_pen_r(p,  30); fnt_pen_f(p, 12);
  fnt_pen_m(p, -12);
  fnt_pen_r(p, -30); fnt_pen_m(p, 25);
}
static void fnt_circ(fnt_pen_t * p) {
  fnt_pen_m(p,   5);
  fnt_pen_r(p,  90); fnt_pen_f(p,  5);
  fnt_pen_r(p, -90); fnt_pen_f(p, 10);
  fnt_pen_r(p, -90); fnt_pen_f(p,  5);
  fnt_pen_r(p,  90); fnt_pen_m(p, 15);
}
static void fnt_grave(fnt_pen_t * p) {
  fnt_pen_m(p,  15);
  fnt_pen_r(p, -30); fnt_pen_f(p, -12);
  fnt_pen_m(p,  12);
  fnt_pen_r(p,  30); fnt_pen_m(p,  15);
}
static void fnt_tilde(fnt_pen_t * p) {
  fnt_pen_r(p,  90); fnt_pen_f(p, 5);
  fnt_pen_r(p, -90); fnt_pen_f(p, 10);
  fnt_pen_r(p, -90); fnt_pen_f(p, 5);
  fnt_pen_r(p,  90); fnt_pen_f(p, 10);
  fnt_pen_r(p,  90); fnt_pen_f(p, 5);
  fnt_pen_m(p, -5);
  fnt_pen_r(p, -90); fnt_pen_m(p, 10);
}

#undef F
#undef LF
#undef LM
#undef M
#undef R
#undef RF
#undef RM

static int fnt_decode_utf8(const char ** str) {
  // https://www.unicode.org/versions/Unicode17.0.0/core-spec/chapter-3/#G27506
  unsigned char a = **str;
  if (a) ++*str;
  if (a < 0x80) return a;
  if (a < 0xc2) return 0xFFFD;
  if (a > 0xf4) return 0xFFFD;

  unsigned char b = (*str)[0];
  if (b < 0x80) return 0xFFFD;
  if (b > 0xbf) return 0xFFFD;

  int res = ((a & ~0xE0) << 6) | (b & ~0xC0);
  if (a < 0xe0) return (*str += 1, res);

  // early checks for "maximal subpart" compliance
  if (a == 0xe0 && b < 0xa0) return 0xFFFD;
  if (a == 0xed && b > 0x9f) return 0xFFFD;
  if (a == 0xf0 && b < 0x90) return 0xFFFD;
  if (a == 0xf4 && b > 0x8f) return 0xFFFD;

  unsigned char c = (*str)[1];
  if (c < 0x80) return (*str += 1, 0xFFFD);
  if (c > 0xbf) return (*str += 1, 0xFFFD);

  res = ((a & ~0xF0) << 12) | ((b & ~0xC0) << 6) | (c & ~0xC0);

  if (a < 0xf0) return (*str += 2, res);

  unsigned char d = (*str)[2];
  if (d < 0x80) return (*str += 2, 0xFFFD);
  if (d > 0xbf) return (*str += 2, 0xFFFD);

  res = ((a & ~0xF8) << 18) | ((b & ~0xC0) << 12) | ((c & ~0xC0) << 6) | (d & ~0xC0);

  return (*str += 3, res);
}
static inline int fnt_is_latin_letter(const char * str) {
  int uni = fnt_decode_utf8(&str);

  if (uni == 0xFFFD) return 0;
  if (uni >= 'A' && uni <= 'Z') return 1;
  if (uni >= 'a' && uni <= 'z') return 1;

  if ((uni & 0xFFFFFFC0) == 0xC0) return (uni != 0xD7 && uni != 0xF7); // multiply/divide signs

  return 0;
}
static int fnt_layout_strong(fnt_pen_t * p, const char ** str) {
  while (*str) {
    int uni = fnt_decode_utf8(str);

    switch (uni) {
      default: fnt_invalid(p); break;

      case 0:    return -1;
      case '\n': return 0;
      case ' ':  return 1;

      case ',': fnt_comma(p); break;
      case '.': fnt_period(p); break;

      case '0': fnt_0(p); break;
      case '1': fnt_1(p); break;
      case '2': fnt_2(p); break;
      case '3': fnt_3(p); break;
      case '4': fnt_4(p); break;
      case '5': fnt_5(p); break;
      case '6': fnt_6(p); break;
      case '7': fnt_7(p); break;
      case '8': fnt_8(p); break;
      case '9': fnt_9(p); break;

      case ':': fnt_colon(p); break;
      case '=': fnt_eq(p); break;

      case 'A': fnt_a_uc(p); break;
      case 'B': fnt_b_uc(p); break;
      case 'C': fnt_c_uc(p); break;
      case 'D': fnt_d_uc(p); break;
      case 'E': fnt_e_uc(p); break;
      case 'F': fnt_f_uc(p); break;
      case 'G': fnt_g_uc(p); break;
      case 'H': fnt_h_uc(p); break;
      case 'I': fnt_i_uc(p); break;
      case 'J': fnt_j_uc(p); break;
      case 'K': fnt_k_uc(p); break;
      case 'L': fnt_l_uc(p); break;
      case 'M': fnt_m_uc(p); break;
      case 'N': fnt_n_uc(p); break;
      case 'O': fnt_o_uc(p); break;
      case 'P': fnt_p_uc(p); break;
      case 'Q': fnt_q_uc(p); break;
      case 'R': fnt_r_uc(p); break;
      case 'S': fnt_s_uc(p); break;
      case 'T': fnt_t_uc(p); break;
      case 'U': fnt_u_uc(p); break;
      case 'V': fnt_v_uc(p); break;
      case 'W': fnt_w_uc(p); break;
      case 'X': fnt_x_uc(p); break;
      case 'Y': fnt_y_uc(p); break;
      case 'Z': fnt_z_uc(p); break;

      case 'a': fnt_a(p); break;
      case 'b': fnt_b(p); break;
      case 'c': fnt_c(p); break;
      case 'd': fnt_d(p); break;
      case 'e': fnt_e(p); break;
      case 'f': fnt_f(p); break;
      case 'g': fnt_g(p); break;
      case 'h': fnt_h(p); break;
      case 'i': {
        if (fnt_is_latin_letter(*str)) {
          fnt_i(p);
        } else {
          fnt_i_eow(p);
        }
        break;
      }
      case 'j': fnt_j(p); break;
      case 'k': fnt_k(p); break;
      case 'l': {
        if (fnt_is_latin_letter(*str)) {
          fnt_l(p);
        } else {
          fnt_l_eow(p);
        }
        break;
      }
      case 'm': fnt_m(p); break;
      case 'n': fnt_n(p); break;
      case 'o': fnt_o(p); break;
      case 'p': fnt_p(p); break;
      case 'q': fnt_q(p); break;
      case 'r': fnt_r(p); break;
      case 's': fnt_s(p); break;
      case 't': fnt_t(p); break;
      case 'u': fnt_u(p); break;
      case 'v': fnt_v(p); break;
      case 'w': fnt_w(p); break;
      case 'x': fnt_x(p); break;
      case 'y': fnt_y(p); break;
      case 'z': fnt_z(p); break;

      case 0xa0: fnt_space(p); break; // non-breaking space

      case 0xc0: FNT_COMP(p, fnt_a_uc, fnt_grave, 0, 50); break;
      case 0xc1: FNT_COMP(p, fnt_a_uc, fnt_acute, 0, 50); break;
      case 0xc2: FNT_COMP(p, fnt_a_uc, fnt_circ,  0, 50); break;
      case 0xc3: FNT_COMP(p, fnt_a_uc, fnt_tilde, 0, 50); break;
      case 0xc7: fnt_c_cedil_uc(p); break;
      case 0xc8: FNT_COMP(p, fnt_e_uc, fnt_grave, 0, 50); break;
      case 0xc9: FNT_COMP(p, fnt_e_uc, fnt_acute, 0, 50); break;
      case 0xca: FNT_COMP(p, fnt_e_uc, fnt_circ,  0, 50); break;
      case 0xcc: FNT_COMP(p, fnt_i_uc, fnt_grave, 5, 50); break;
      case 0xcd: FNT_COMP(p, fnt_i_uc, fnt_acute, 5, 50); break;
      case 0xce: FNT_COMP(p, fnt_i_uc, fnt_circ,  5, 50); break;
      case 0xd1: FNT_COMP(p, fnt_n_uc, fnt_tilde, 0, 50); break;
      case 0xd2: FNT_COMP(p, fnt_o_uc, fnt_grave, 0, 50); break;
      case 0xd3: FNT_COMP(p, fnt_o_uc, fnt_acute, 0, 50); break;
      case 0xd4: FNT_COMP(p, fnt_o_uc, fnt_circ,  0, 50); break;
      case 0xd5: FNT_COMP(p, fnt_o_uc, fnt_tilde, 0, 50); break;
      case 0xd9: FNT_COMP(p, fnt_u_uc, fnt_grave, 0, 50); break;
      case 0xda: FNT_COMP(p, fnt_u_uc, fnt_acute, 0, 50); break;
      case 0xdb: FNT_COMP(p, fnt_u_uc, fnt_circ,  0, 50); break;

      case 0xe0: FNT_COMP(p, fnt_a, fnt_grave, 0, 40); break;
      case 0xe1: FNT_COMP(p, fnt_a, fnt_acute, 0, 40); break;
      case 0xe2: FNT_COMP(p, fnt_a, fnt_circ,  0, 40); break;
      case 0xe3: FNT_COMP(p, fnt_a, fnt_tilde, 0, 40); break;
      case 0xe7: fnt_c_cedil(p); break;
      case 0xe8: FNT_COMP(p, fnt_e, fnt_grave, 0, 40); break;
      case 0xe9: FNT_COMP(p, fnt_e, fnt_acute, 0, 40); break;
      case 0xea: FNT_COMP(p, fnt_e, fnt_circ,  0, 40); break;
      case 0xec: FNT_COMP(p, fnt_i_accent, fnt_grave, 5, 40); break;
      case 0xed: FNT_COMP(p, fnt_i_accent, fnt_acute, 5, 40); break;
      case 0xee: FNT_COMP(p, fnt_i_accent, fnt_circ,  5, 40); break;
      case 0xf1: FNT_COMP(p, fnt_n, fnt_tilde, 0, 40); break;
      case 0xf2: FNT_COMP(p, fnt_o, fnt_grave, 0, 40); break;
      case 0xf3: FNT_COMP(p, fnt_o, fnt_acute, 0, 40); break;
      case 0xf4: FNT_COMP(p, fnt_o, fnt_circ,  0, 40); break;
      case 0xf5: FNT_COMP(p, fnt_o, fnt_tilde, 0, 40); break;
      case 0xf9: FNT_COMP(p, fnt_u, fnt_grave, 0, 40); break;
      case 0xfa: FNT_COMP(p, fnt_u, fnt_acute, 0, 40); break;
      case 0xfb: FNT_COMP(p, fnt_u, fnt_circ,  0, 40); break;
    }
  }

  return -1;
}
static void fnt_dummy(void * bmp, int x1, int y1, int x2, int y2) {}
void fnt_layout(fnt_pen_t * p, const char * str, int max_x) {
  // TODO: assert p->line

  int sx = p->x;
  while (*str) {
    if (max_x > 0) {
      const char * next = str;

      fnt_pen_t tmp_p = *p;
      tmp_p.line = fnt_dummy;

      fnt_layout_strong(&tmp_p, &next);

      // Did we advance AND it overflows AND we are not at the start of line
      if (next != str && tmp_p.x >= max_x && (int)p->x != sx) {
        p->y += 75;
        p->x = sx;
        continue;
      }
    }

    switch (fnt_layout_strong(p, &str)) {
      case -1: return;
      case 0: {
        p->y += 75;
        p->x = sx;
        break;
      }
      case 1: {
        fnt_space(p);
        break;
      }
    }
  } 
}

static void fnt_metrics_fn(void * ptr, int x1, int y1, int x2, int y2) {
  fnt_metrics_t * m = ptr;

  if (x1 < m->min_x) m->min_x = x1;
  if (x2 < m->min_x) m->min_x = x2;
  if (y1 < m->min_y) m->min_y = y1;
  if (y2 < m->min_y) m->min_y = y2;

  if (x1 > m->max_x) m->max_x = x1;
  if (x2 > m->max_x) m->max_x = x2;
  if (y1 > m->max_y) m->max_y = y1;
  if (y2 > m->max_y) m->max_y = y2;
}
void fnt_metrics(fnt_metrics_t * m, const char * str, int page_w) {
  *m = (fnt_metrics_t){0};

  fnt_pen_t p = {
    .line = fnt_metrics_fn,
    .ptr  = m,
  };
  fnt_layout(&p, str, page_w);

  // Adds the pen final position. This covers cases of strings ending with
  // non-drawing movements like new-lines.
  fnt_metrics_fn(m, p.x, p.y, p.x, p.y);
}

#endif
#endif
