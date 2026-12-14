#ifndef OCRA_H
#define OCRA_H

#include <cairo.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wayland-client.h>

#define OCR_PATH "/tmp/ocra-ocr.png"

/* ---------- shared types ---------- */

enum app_mode {
  MODE_SHOT,
  MODE_TEXT,
};

struct box {
  double x, y, w, h;
};

struct buffer {
  struct wl_buffer *wl;
  cairo_surface_t *cairo;
  int busy; /* 1 while the compositor is using it */
};

struct ocr_word {
  struct box bounds; /* screen-space coordinates */
  char *text;
  int line;
  int selected;
};
/* Snapshot of UI state passed from main.c to draw.c */
struct draw_state {
  enum app_mode mode;
  int dragging;
  struct box active_box;
};

/* ---------- geometry helpers ---------- */

static inline struct box make_box(double x0, double y0, double x1, double y1) {
  struct box b;
  b.x = x0 < x1 ? x0 : x1;
  b.y = y0 < y1 ? y0 : y1;
  b.w = x0 < x1 ? x1 - x0 : x0 - x1;
  b.h = y0 < y1 ? y1 - y0 : y0 - y1;
  return b;
}

static inline int inside(struct box b, double x, double y) {
  return x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h;
}

/* ---------- overlay lifecycle (main.c) ---------- */

void hide_overlay(void);
void show_overlay(void);

/* ---------- screenshotting (screenshot.c) ---------- */

/* Runs `grim -g ...` to save `b` to `path`. Returns 0 on success. */
int run_grim(struct box b, const char *path);

/* Hides overlay, saves timestamped PNG to ~/Pictures, restores overlay. */
int capture_box(struct box b);

/* ---------- OCR & text selection (ocr.c) ---------- */

/* Runs Tesseract on `image_path` and offsets word boxes by `region.x/y`. */
int run_ocr(const char *image_path, struct box region);
void free_words(void);

/* Read-only access for draw.c so OCR doesn't need Cairo */
const struct ocr_word *ocr_get_words(size_t *count);

/* Drag-to-select recognized words and copy via wl-copy */
void ocr_start_selection(double x, double y);
void update_selection(double x, double y);
void copy_selection(void);

/* ---------- drawing (draw.c) ---------- */

void draw_label(cairo_t *cr, const char *text, double x, double y);
void draw_words(cairo_t *cr);
void paint(struct buffer *b, const struct draw_state *state);

#endif /* OCRA_H */
