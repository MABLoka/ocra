#define _POSIX_C_SOURCE 200809L
#include "ocra.h"
#include <leptonica/allheaders.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tesseract/capi.h>

static struct ocr_word *words;
static size_t nwords;

static double sel_x, sel_y;

const struct ocr_word *ocr_get_words(size_t *count) {
  if (count)
    *count = nwords;
  return words;
}

static int overlaps(struct box a, struct box b) {
  return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h &&
         b.y < a.y + a.h;
}

void free_words(void) {
  for (size_t i = 0; i < nwords; i++)
    free(words[i].text);
  free(words);
  words = NULL;
  nwords = 0;
}

int run_ocr(const char *path, struct box region) {
  free_words();
  if (region.w <= 0 || region.h <= 0)
    return -1;

  PIX *pix = pixRead(path);
  if (!pix)
    return -1;

  /* image pixels per logical pixel (2 on a 2x HiDPI screen) */
  double scale = pixGetWidth(pix) / region.w;
  int rc = -1;

  TessBaseAPI *api = TessBaseAPICreate();
  if (TessBaseAPIInit3(api, NULL, "eng") == 0) {
    TessBaseAPISetImage2(api, pix);
    if (TessBaseAPIRecognize(api, NULL) == 0) {
      rc = 0;
      TessResultIterator *ri = TessBaseAPIGetIterator(api);
      if (ri) {
        TessPageIterator *pi = TessResultIteratorGetPageIterator(ri);
        int line = -1;
        size_t cap = 0;
        do {
          if (TessPageIteratorIsAtBeginningOf(pi, RIL_TEXTLINE))
            line++;
          char *txt = TessResultIteratorGetUTF8Text(ri, RIL_WORD);
          int x1, y1, x2, y2;
          if (txt && *txt &&
              TessPageIteratorBoundingBox(pi, RIL_WORD, &x1, &y1, &x2, &y2)) {
            if (nwords == cap) {
              size_t new_cap = cap ? cap * 2 : 64;
              struct ocr_word *tmp = realloc(words, new_cap * sizeof *words);
              if (!tmp) {
                TessDeleteText(txt);
                rc = -1;
                break;
              }
              words = tmp;
              cap = new_cap;
            }
            words[nwords++] = (struct ocr_word){
                .text = strdup(txt),
                .line = line,
                .bounds = {region.x + x1 / scale, region.y + y1 / scale,
                           (x2 - x1) / scale, (y2 - y1) / scale},
            };
          }
          if (txt)
            TessDeleteText(txt);
        } while (TessPageIteratorNext(pi, RIL_WORD));
        TessResultIteratorDelete(ri);
      }
    }
  } else {
    fprintf(stderr,
            "tesseract init failed (is tesseract-data-eng installed?)\n");
  }

  TessBaseAPIDelete(api);
  pixDestroy(&pix);
  return rc;
}

void ocr_start_selection(double x, double y) {
  sel_x = x;
  sel_y = y;
  update_selection(x, y);
}

void update_selection(double ptr_x, double ptr_y) {
  struct box s = make_box(sel_x, sel_y, ptr_x, ptr_y);
  if (s.w < 1)
    s.w = 1; /* a plain click still selects one word */
  if (s.h < 1)
    s.h = 1;
  for (size_t i = 0; i < nwords; i++)
    words[i].selected = overlaps(s, words[i].bounds);
}

void copy_selection(void) {
  int any = 0;
  for (size_t i = 0; i < nwords; i++)
    any |= words[i].selected;
  if (!any)
    return;

  FILE *p = popen("wl-copy", "w");
  if (!p)
    return;

  int first = 1, prev_line = -1;
  for (size_t i = 0; i < nwords; i++) {
    if (!words[i].selected)
      continue;
    if (!first)
      fputc(words[i].line != prev_line ? '\n' : ' ', p);
    fputs(words[i].text, p);
    prev_line = words[i].line;
    first = 0;
  }
  pclose(p);
}
