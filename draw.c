#include "ocra.h"
#include <pango/pangocairo.h>

void draw_words(cairo_t *cr) {
  size_t n = 0;
  const struct ocr_word *words = ocr_get_words(&n);
  cairo_set_source_rgba(cr, 0.2, 0.6, 1.0, 0.35);
  for (size_t i = 0; i < n; i++) {
    if (!words[i].selected)
      continue;
    struct box r = words[i].bounds;
    cairo_rectangle(cr, r.x, r.y, r.w, r.h);
  }
  cairo_fill(cr);
}

void draw_label(cairo_t *cr, const char *text, double x, double y) {
  PangoLayout *layout = pango_cairo_create_layout(cr);
  PangoFontDescription *font =
      pango_font_description_from_string("Sans Bold 14");
  pango_layout_set_font_description(layout, font);
  pango_layout_set_text(layout, text, -1);
  cairo_move_to(cr, x, y);
  pango_cairo_show_layout(cr, layout);
  pango_font_description_free(font);
  g_object_unref(layout);
}

void paint(struct buffer *b, const struct draw_state *st) {
  cairo_t *cr = cairo_create(b->cairo);

  /* dim background */
  cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
  cairo_set_source_rgba(cr, 0, 0, 0, 0.5);
  cairo_paint(cr);

  struct box bx = st->active_box;

  /* finished theBox, plus the one being dragged */

  /* clear the inside so the desktop shows through, like slurp */
  cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
  cairo_set_source_rgba(cr, 0, 0, 0, 0);
  cairo_rectangle(cr, bx.x, bx.y, bx.w, bx.h);
  cairo_fill(cr);

  /* outline */
  double dashes[] = {8.0, 4.0}; /* 8px line, 4px gap */
  cairo_set_dash(cr, dashes, 2, 0.0);
  cairo_set_line_width(cr, 1);
  cairo_set_source_rgb(cr, 0.8, 0.8, 0.8);
  cairo_rectangle(cr, bx.x, bx.y, bx.w, bx.h);
  cairo_stroke(cr);

  cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
  cairo_set_source_rgb(cr, 1, 1, 1);

  if (st->mode == MODE_TEXT)
    draw_words(cr);
  if (st->dragging) {
    char label[32];
    snprintf(label, sizeof label, "%d × %d", (int)bx.w, (int)bx.h);
    draw_label(cr, label, bx.x, bx.y + bx.h + 6);
  } else {
    if (st->mode == MODE_TEXT)
      draw_label(cr, "OCR", 20, 20);
    else if (st->mode == MODE_SHOT)
      draw_label(cr, "Screenshot", 20, 20);
  }

  cairo_destroy(cr);
  cairo_surface_flush(b->cairo);
}
