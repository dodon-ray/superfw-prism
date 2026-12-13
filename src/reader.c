/*
 * SuperFW - built-in TXT novel reader.
 *
 * Reads UTF-8 text files from the SD card, paginates them with the firmware
 * font (CJK glyphs are 12x16, ASCII is variable width), and stores bookmarks
 * plus display settings on the SD card.
 */

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "common.h"
#include "gbahw.h"
#include "fonts/font_render.h"
#include "utf_util.h"
#include "settings.h"
#include "fatfs/ff.h"
#include "nanoprintf.h"
#include "reader.h"

#define RD_PATH_LEN      300
#define RD_MAX_ENT       64
#define RD_NAME_LEN      80
#define RD_ROWS          7            /* visible rows in the browser */
#define RD_LINES         9            /* max text lines per page (full screen) */
#define RD_LINE_BYTES    128
#define RD_WIN_SIZE      4096

#define RD_CFG_PATH      "/.superfw/reader.cfg"
#define RD_BM_PATH       "/.superfw/bookmark.txt"
#define RD_LAST_PATH     "/.superfw/lastpos.txt"

/* Palette slots used by the reader (cover art owns 20..235). */
#define RD_C_PAPER       250
#define RD_C_INK         251
#define RD_C_DIM         252
#define RD_C_BAR         253
#define RD_C_ACC         254
#define RD_C_CHR         255   /* chrome text on the dark bars */
/* Palette slots owned by the menu chrome (see menu.c). */
#ifndef BAR_DARK
#define BAR_DARK         11
#endif
#ifndef AC_COLOR
#define AC_COLOR          8
#endif

enum {
  ENC_UTF8 = 0,
  ENC_GBK,
  ENC_UTF16LE,
  ENC_UTF16BE,
};

enum {
  RM_BROWSE = 0,
  RM_READ,
  RM_MENU,
  RM_BMS,
};

enum {
  MI_FONT = 0,
  MI_FG,
  MI_BG,
  MI_EYE,
  MI_FULL,
  MI_HINT,
  MI_ENC,
  MI_JUMPF,
  MI_JUMPB,
  MI_BMS,
  MI_ADDBM,
  MI_CLOSE,
  MI_EXIT,
  MI_MAX,
};

static const uint16_t fg_pal[6] = {
  0x0000,   /* black      */
  0x1CE7,   /* dark grey  */
  0x088A,   /* navy       */
  0x28C3,   /* coffee     */
  0x0CE5,   /* dark green */
  0x2C64,   /* wine red   */
};

static const uint16_t bg_pal[6] = {
  0x7FFF,   /* white      */
  0x7BBA,   /* cream      */
  0x6FDD,   /* pale cyan  */
  0x7FBD,   /* pale pink  */
  0x6B5A,   /* light grey */
  0x0842,   /* night      */
};

#define RD_EYE_BG  0x63B9    /* 199,237,204 */

static const char *ui_zh[30] = {
  "字号", "标准", "放大", "文字颜色", "背景颜色", "护眼模式", "开", "关",
  "书签", "添加书签", "返回目录", "退出阅读", "暂无书签", "已是第一页", "已是最后一页",
  "无法读取此文件",
  "编码", "自动", "全屏阅读", "UTF-8", "GBK/GB2312", "UTF-16 LE", "UTF-16 BE",
  "无法识别编码", "前进 10%", "后退 10%", "",
  "底部提示", "显示", "隐藏",
};
static const char *ui_en[30] = {
  "Font size", "Normal", "Large", "Text colour", "Background", "Eye comfort",
  "On", "Off", "Bookmarks", "Add bookmark", "Back to list", "Exit reader",
  "No bookmarks yet", "First page", "Last page", "Cannot read this file",
  "Encoding", "Auto", "Full screen", "UTF-8", "GBK/GB2312", "UTF-16 LE", "UTF-16 BE",
  "Unknown encoding", "Forward 10%", "Back 10%", "",
  "Footer hints", "Shown", "Hidden",
};

typedef struct {
  char     path[RD_PATH_LEN];
  uint32_t off;
  char     label[28];
} t_bm;

typedef struct {
  bool     active;
  uint8_t  mode;

  /* browser */
  char     dir[RD_PATH_LEN];
  uint16_t ent_cnt;
  uint16_t ent_sel;
  char     ent_name[RD_MAX_ENT][RD_NAME_LEN];
  uint8_t  ent_dir[RD_MAX_ENT];

  /* file */
  char     file[RD_PATH_LEN];
  FIL      fil;
  bool     fil_open;
  uint32_t fsize;
  uint32_t data_off;    /* first byte after the BOM */
  uint8_t  enc;         /* detected encoding */
  uint8_t  enc_force;   /* 0 = auto, else ENC_* + 1 */
  uint8_t  full;        /* full screen reading (no header/footer) */
  uint8_t  hint;        /* show footer key hints */
  bool     not_utf8;
  bool     direct;      /* launched straight from the ROM browser */
  uint8_t  junk;        /* 0 ok, 1 = all 0x00 from the card, 2 = all 0xFF */

  uint32_t page_off;
  uint32_t page_end;
  uint32_t ring[48];
  uint8_t  ring_cnt;

  /* layout result */
  char     lines[RD_LINES][RD_LINE_BYTES];

  /* settings */
  uint8_t  font_big;
  uint8_t  fg;
  uint8_t  bg;
  uint8_t  eye;

  /* menu / bookmarks */
  uint8_t  menu_sel;
  uint8_t  bm_sel;
  uint16_t bm_cnt;
  t_bm     bm[16];

  char     msg[40];
  uint8_t  msg_timer;
} t_reader;

#define RD_EWRAM __attribute__((section(".sbss")))
static t_reader rd RD_EWRAM;

/* SD read window so pagination does not hit the card once per character. */
static uint8_t  win[RD_WIN_SIZE] RD_EWRAM;
static uint32_t win_off;
static uint16_t win_len;

/* Footer hint strings (index: 0 browse, 1 read, 2 menu, 3 bookmarks). */
static const char *rd_hint(unsigned i) {
  static const char *zh[5] = {
    "A 打开  B 返回  上下 选择",
    "A 菜单  B 返回  LR 翻页  Start 书签",
    "A 确定  B 返回  LR 调整",
    "A 跳转  B 返回",
    "B 返回",
  };
  static const char *en[5] = {
    "A:open  B:back  Up/Down:select",
    "A:menu  B:back  L/R:page  Start:mark",
    "A:ok  B:back  L/R:change",
    "A:jump  B:back",
    "B:back",
  };
  return (lang_id != 0) ? zh[i] : en[i];
}

static const char *ui(unsigned i) {
  return (lang_id != 0) ? ui_zh[i] : ui_en[i];
}

/* ------------------------------------------------------------------ */
/* small helpers                                                       */
/* ------------------------------------------------------------------ */

static void rd_fill(volatile uint8_t *frame, uint8_t color) {
  dma_memset16(&frame[0], dup8(color), SCREEN_WIDTH * SCREEN_HEIGHT / 2);
}

static void rd_text(const char *s, volatile uint8_t *frame, unsigned x, unsigned y,
                    uint8_t color) {
  if (!*s || x >= SCREEN_WIDTH)
    return;
  draw_text_idx8_bus16(s, (uint8_t *)&frame[y * SCREEN_WIDTH + x], SCREEN_WIDTH, color);
}

static void rd_text_cap(const char *s, volatile uint8_t *frame, unsigned x, unsigned y,
                        unsigned maxw, uint8_t color) {
  if (!*s || maxw < 8 || x >= SCREEN_WIDTH)
    return;
  char tmp[96];
  unsigned n = font_width_cap(s, maxw);
  if (n >= sizeof(tmp))
    n = sizeof(tmp) - 1;
  memcpy(tmp, s, n);
  tmp[n] = 0;
  rd_text(tmp, frame, x, y, color);
}

static unsigned rd_text_w(const char *s) {
  return font_width(s);
}

static uint16_t rd_rgb_blend(uint16_t a, uint16_t b) {
  unsigned ar = (a >> 10) & 31, ag = (a >> 5) & 31, ab = a & 31;
  unsigned br = (b >> 10) & 31, bg = (b >> 5) & 31, bb = b & 31;
  unsigned r = (ar + br) / 2, g = (ag + bg) / 2, bl = (ab + bb) / 2;
  return (r << 10) | (g << 5) | bl;
}

static int rd_lum(uint16_t c) {
  int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
  return r * 3 + g * 6 + b;
}

static void rd_palette(void) {
  uint16_t fg = rd.eye ? 0x18E3 : fg_pal[rd.fg % 6];
  uint16_t bg = rd.eye ? RD_EYE_BG : bg_pal[rd.bg % 6];

  /* Keep enough contrast: a dark page gets light ink even if the saved text
   * colour is black (and vice versa). The user setting itself is untouched. */
  int lb = rd_lum(bg), lf = rd_lum(fg);
  if (lf - lb < 90 && lf - lb > -90)
    fg = (lb < 380) ? 0x7FFF : 0x0000;

  MEM_PALETTE[RD_C_PAPER] = bg;
  MEM_PALETTE[RD_C_INK]   = fg;
  MEM_PALETTE[RD_C_DIM]   = rd_rgb_blend(fg, bg);
  /* Chrome matches the firmware theme: dark bars + accent line. */
  MEM_PALETTE[RD_C_BAR]   = MEM_PALETTE[BAR_DARK];
  MEM_PALETTE[RD_C_CHR]   = rd_rgb_blend(rd_rgb_blend(MEM_PALETTE[BAR_DARK], 0x7FFF),
                                          0x7FFF);
  MEM_PALETTE[RD_C_ACC]   = MEM_PALETTE[AC_COLOR];
}

static void rd_msg(const char *m) {
  strncpy(rd.msg, m, sizeof(rd.msg) - 1);
  rd.msg[sizeof(rd.msg) - 1] = 0;
  rd.msg_timer = 90;
}

/* ------------------------------------------------------------------ */
/* settings / bookmarks                                                */
/* ------------------------------------------------------------------ */

static void rd_ensure_dir(void) {
  DIR d;
  if (f_opendir(&d, "/.superfw") == FR_OK)
    f_closedir(&d);
  else
    f_mkdir("/.superfw");
}

static void rd_load_cfg(void) {
  FIL f;
  rd.font_big = 0; rd.fg = 0; rd.bg = 1; rd.eye = 0;
  rd.enc_force = 0; rd.full = 0; rd.hint = 1;
  if (f_open(&f, RD_CFG_PATH, FA_READ) != FR_OK)
    return;
  char buf[192];
  UINT br = 0;
  if (f_read(&f, buf, sizeof(buf) - 1, &br) == FR_OK) {
    buf[br] = 0;
    char *p = buf;
    while (p && *p) {
      char *nl = strchr(p, '\n');
      if (nl) *nl = 0;
      if (!strncmp(p, "font=", 5)) rd.font_big = (uint8_t)(p[5] == '1');
      else if (!strncmp(p, "fg=", 3)) rd.fg = (uint8_t)((p[3] - '0') % 6);
      else if (!strncmp(p, "bg=", 3)) rd.bg = (uint8_t)((p[3] - '0') % 6);
      else if (!strncmp(p, "eye=", 4)) rd.eye = (uint8_t)(p[4] == '1');
      /* Encoding is per book now (stored next to the position), a global
         value here would force one book's choice onto the next one. */
      else if (!strncmp(p, "full=", 5)) rd.full = (uint8_t)(p[5] == '1');
      else if (!strncmp(p, "hint=", 5)) rd.hint = (uint8_t)(p[5] == '1');
      p = nl ? nl + 1 : NULL;
    }
  }
  f_close(&f);
}

static void rd_save_cfg(void) {
  FIL f;
  if (f_open(&f, RD_CFG_PATH, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
    return;
  char buf[64];
  npf_snprintf(buf, sizeof(buf), "font=%u\nfg=%u\nbg=%u\neye=%u\nfull=%u\nhint=%u\n",
               rd.font_big, rd.fg, rd.bg, rd.eye, rd.full, rd.hint);
  UINT bw;
  f_write(&f, buf, strlen(buf), &bw);
  f_close(&f);
}

static void rd_load_bms(void) {
  rd.bm_cnt = 0;
  FIL f;
  if (f_open(&f, RD_BM_PATH, FA_READ) != FR_OK)
    return;
  char line[220];
  UINT br;
  unsigned used = 0;
  while (rd.bm_cnt < 16) {
    unsigned n = 0;
    /* read one line */
    while (n < sizeof(line) - 1) {
      char c;
      if (f_read(&f, &c, 1, &br) != FR_OK || br != 1)
        break;
      if (c == '\n')
        break;
      if (c == '\r')
        continue;
      line[n++] = c;
    }
    line[n] = 0;
    if (!n && f_eof(&f))
      break;
    if (!n)
      continue;
    char *p1 = strchr(line, '|');
    char *p2 = p1 ? strchr(p1 + 1, '|') : NULL;
    if (!p1 || !p2)
      continue;
    *p1 = 0; *p2 = 0;
    t_bm *b = &rd.bm[rd.bm_cnt];
    strncpy(b->path, line, sizeof(b->path) - 1);
    b->off = (uint32_t)strtoul(p1 + 1, NULL, 10);
    strncpy(b->label, p2 + 1, sizeof(b->label) - 1);
    rd.bm_cnt++;
    used = 0;
    (void)used;
  }
  f_close(&f);
}

static void rd_save_bms(void) {
  FIL f;
  if (f_open(&f, RD_BM_PATH, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
    return;
  UINT bw;
  for (unsigned i = 0; i < rd.bm_cnt; i++) {
    char line[240];
    unsigned n = npf_snprintf(line, sizeof(line), "%s|%lu|%s\n",
                              rd.bm[i].path, (unsigned long)rd.bm[i].off, rd.bm[i].label);
    f_write(&f, line, n, &bw);
  }
  f_close(&f);
}

/* Per book encoding memory: 8 slots of "hhhh=e", hhhh is a hash of the full
   book path.  Storing the hash instead of the path keeps the file tiny. */
#define RD_ENC_PATH   "/.superfw/reader-enc.txt"
#define RD_ENC_MAX    8

static uint16_t rd_enc_hash(const char *p) {
  uint32_t h = 2166136261u;
  while (*p) {
    h ^= (uint8_t)*p++;
    h *= 16777619u;
  }
  uint16_t v = (uint16_t)(h ^ (h >> 16));
  return v ? v : 1;
}

static unsigned rd_enc_load(uint16_t *hs, uint8_t *es) {
  FIL f;
  unsigned n = 0;
  if (f_open(&f, RD_ENC_PATH, FA_READ) != FR_OK)
    return 0;
  char buf[128];
  UINT br = 0;
  if (f_read(&f, buf, sizeof(buf) - 1, &br) == FR_OK) {
    buf[br] = 0;
    char *p = buf;
    while (p && *p && n < RD_ENC_MAX) {
      char *nl = strchr(p, '\n');
      if (nl) *nl = 0;
      if (strlen(p) >= 6 && p[4] == '=') {
        hs[n] = (uint16_t)strtoul(p, NULL, 16);
        es[n] = (uint8_t)((p[5] - '0') % 5);
        n++;
      }
      p = nl ? nl + 1 : NULL;
    }
  }
  f_close(&f);
  return n;
}

static uint8_t rd_enc_lookup(const char *path) {
  uint16_t hs[RD_ENC_MAX];
  uint8_t es[RD_ENC_MAX];
  unsigned n = rd_enc_load(hs, es);
  uint16_t h = rd_enc_hash(path);
  for (unsigned i = 0; i < n; i++)
    if (hs[i] == h)
      return es[i];
  return 0;
}

static void rd_enc_store(const char *path, uint8_t enc) {
  uint16_t hs[RD_ENC_MAX];
  uint8_t es[RD_ENC_MAX];
  unsigned n = rd_enc_load(hs, es);
  uint16_t h = rd_enc_hash(path);
  uint16_t oh[RD_ENC_MAX];
  uint8_t oe[RD_ENC_MAX];
  unsigned w = 0;
  oh[w] = h; oe[w] = enc; w++;            /* the book we just set goes first */
  for (unsigned i = 0; i < n && w < RD_ENC_MAX; i++)
    if (hs[i] != h) { oh[w] = hs[i]; oe[w] = es[i]; w++; }
  char buf[96];
  unsigned len = 0;
  for (unsigned i = 0; i < w && len + 8 < sizeof(buf); i++)
    len += npf_snprintf(buf + len, sizeof(buf) - len, "%04x=%u\n", oh[i], oe[i]);
  FIL f;
  if (f_open(&f, RD_ENC_PATH, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
    return;
  UINT bw;
  f_write(&f, buf, len, &bw);
  f_close(&f);
}

static uint32_t rd_load_last(void) {
  FIL f;
  if (f_open(&f, RD_LAST_PATH, FA_READ) != FR_OK)
    return 0;
  char line[RD_PATH_LEN + 24];
  UINT br;
  uint32_t off = 0;
  unsigned n = 0;
  while (n < sizeof(line) - 1) {
    char c;
    if (f_read(&f, &c, 1, &br) != FR_OK || br != 1)
      break;
    if (c == '\n')
      break;
    if (c != '\r')
      line[n++] = c;
  }
  line[n] = 0;
  f_close(&f);
  char *p = strchr(line, '|');
  if (p) {
    *p = 0;
    if (!strcmp(line, rd.file))
      off = (uint32_t)strtoul(p + 1, NULL, 10);
  }
  return off;
}

static void rd_save_last(uint32_t off) {
  FIL f;
  if (f_open(&f, RD_LAST_PATH, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
    return;
  char line[RD_PATH_LEN + 24];
  unsigned n = npf_snprintf(line, sizeof(line), "%s|%lu\n", rd.file, (unsigned long)off);
  UINT bw;
  f_write(&f, line, n, &bw);
  f_close(&f);
}

/* ------------------------------------------------------------------ */
/* file access                                                         */
/* ------------------------------------------------------------------ */

/* A freshly mounted card can answer a read with a block of 0x00 or 0xFF.
   Reading such a block as text turns the whole book into replacement glyphs,
   so treat it as a failed read and retry a couple of times. */
static uint8_t rd_win_junk(const uint8_t *p, unsigned n) {
  if (n < 32)
    return 0;
  uint8_t v = p[0];
  if (v != 0x00 && v != 0xFF)
    return 0;
  for (unsigned i = 1; i < n; i++)
    if (p[i] != v)
      return 0;
  return v ? 2 : 1;
}

static bool rd_win(uint32_t off) {
  if (off >= rd.fsize)
    return false;
  if (off >= win_off && off < win_off + win_len)
    return true;
  UINT br = 0;
  uint32_t want = rd.fsize - off;
  if (want > RD_WIN_SIZE)
    want = RD_WIN_SIZE;
  br = 0;
  for (unsigned attempt = 0; attempt < 4; attempt++) {
    if (attempt) {
      /* Give a slow card a moment to come back before asking again. */
      for (volatile unsigned spin = 0; spin < 400000; spin++)
        ;
    }
    if (f_lseek(&rd.fil, off) != FR_OK)
      return false;
    if (f_read(&rd.fil, win, want, &br) != FR_OK)
      return false;
    if (!rd_win_junk(win, br))
      break;
  }
  win_off = off;
  win_len = (uint16_t)br;
  if (!win_len)
    return false;
  uint8_t j = rd_win_junk(win, win_len);
  if (j)
    rd.junk = j;
  else if (off == 0)
    rd.junk = 0;
  return off < win_off + win_len;
}

static int rd_byte_at(uint32_t off) {
  if (off >= rd.fsize)
    return -1;
  if (off < win_off || off >= win_off + win_len) {
    if (!rd_win(off))
      return -1;
  }
  return win[off - win_off];
}

/* The bootloader copies res/cheat_gbk.bin (126x190 uint16) to SDRAM; reuse it
 * as the GBK -> Unicode table instead of growing the EWRAM image.
 * It is copied twice: 0x09D60000 (also used by the cheat importer) and
 * 0x09E40000, right above the font assets. On some real SD cards the SDRAM
 * area behind the patch DB comes back blank, so probe both copies once per
 * session and use the one that actually holds the table. */
#define RD_GBK_PRIMARY   ((const uint16_t *)0x09E40000)
#define RD_GBK_FALLBACK  ((const uint16_t *)0x09D60000)

static const uint16_t *rd_gbk = RD_GBK_FALLBACK;
static bool rd_gbk_valid;

/* GB2312 part of the same table, baked into the firmware image (EWRAM).
   It is tried first so that common Chinese text never depends on SDRAM. */
extern const uint16_t gb2312_tbl[];

static unsigned rd_gb2312_lookup(int c0, int c1) {
  if (c0 < 0xA1 || c0 > 0xF7 || c1 < 0xA1 || c1 > 0xFE)
    return 0;
  return gb2312_tbl[(c0 - 0xA1) * 94 + (c1 - 0xA1)];
}

static uint16_t rd_gbk_raw(const uint16_t *tab, int c0, int c1) {
  return tab[(c0 - 0x81) * 190 + c1 - 0x40 - (c1 > 0x7F)];
}

static bool rd_gbk_ok(const uint16_t *tab) {
  return rd_gbk_raw(tab, 0xD2, 0xBB) == 0x4E00 &&  /* 一 */
         rd_gbk_raw(tab, 0xB5, 0xC4) == 0x7684 &&  /* 的 */
         rd_gbk_raw(tab, 0xBD, 0xA3) == 0x5251;    /* 剑 */
}

static void rd_gbk_pick(void) {
  if (rd_gbk_ok(RD_GBK_PRIMARY))
    rd_gbk = RD_GBK_PRIMARY;
  else if (rd_gbk_ok(RD_GBK_FALLBACK))
    rd_gbk = RD_GBK_FALLBACK;
  else
    rd_gbk = RD_GBK_PRIMARY;
  rd_gbk_valid = rd_gbk_ok(rd_gbk);
}

static unsigned rd_utf8_enc(uint32_t cp, char *o) {
  if (cp < 0x80) {
    o[0] = (char)cp;
    return 1;
  }
  if (cp < 0x800) {
    o[0] = (char)(0xC0 | (cp >> 6));
    o[1] = (char)(0x80 | (cp & 0x3F));
    return 2;
  }
  if (cp < 0x10000) {
    o[0] = (char)(0xE0 | (cp >> 12));
    o[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
    o[2] = (char)(0x80 | (cp & 0x3F));
    return 3;
  }
  o[0] = (char)(0xF0 | ((cp >> 18) & 0x07));
  o[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
  o[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
  o[3] = (char)(0x80 | (cp & 0x3F));
  return 4;
}

/* Returns the unicode codepoint starting at `off`, or -1 at EOF.
 * Undecodable bytes become U+FFFD and always consume at least one byte so
 * pagination can never stall. */
static int rd_char_at(uint32_t off, uint32_t *cp, uint8_t *len) {
  int c0 = rd_byte_at(off);
  if (c0 < 0)
    return -1;

  if (rd.enc == ENC_GBK) {
    if (c0 < 0x80) {
      *cp = (uint32_t)c0;
      *len = 1;
      return 0;
    }
    int c1 = rd_byte_at(off + 1);
    if (c0 >= 0x81 && c0 <= 0xFE && c1 >= 0x40 && c1 != 0x7F && c1 <= 0xFE) {
      unsigned v = rd_gb2312_lookup(c0, c1);
      if (!v && rd_gbk_valid)
        v = rd_gbk[(c0 - 0x81) * 190 + c1 - 0x40 - (c1 > 0x7F)];
      *cp = v ? v : 0xFFFD;
      *len = 2;
      return 0;
    }
    *cp = 0xFFFD;
    *len = 1;
    return 0;
  }

  if (rd.enc == ENC_UTF16LE || rd.enc == ENC_UTF16BE) {
    int b1 = rd_byte_at(off + 1);
    if (b1 < 0) {
      *cp = 0xFFFD;
      *len = 1;
      return 0;
    }
    unsigned u = (rd.enc == ENC_UTF16LE) ? ((unsigned)c0 | ((unsigned)b1 << 8))
                                         : (((unsigned)c0 << 8) | (unsigned)b1);
    if (u >= 0xD800 && u <= 0xDBFF) {
      int b2 = rd_byte_at(off + 2), b3 = rd_byte_at(off + 3);
      if (b3 >= 0) {
        unsigned lo = (rd.enc == ENC_UTF16LE) ? ((unsigned)b2 | ((unsigned)b3 << 8))
                                              : (((unsigned)b2 << 8) | (unsigned)b3);
        if (lo >= 0xDC00 && lo <= 0xDFFF) {
          *cp = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00);
          *len = 4;
          return 0;
        }
      }
      *cp = 0xFFFD;
      *len = 2;
      return 0;
    }
    *cp = u;
    *len = 2;
    return 0;
  }

  /* UTF-8 */
  if (c0 < 0x80) {
    *cp = (uint32_t)c0;
    *len = 1;
    return 0;
  }
  uint8_t need;
  uint32_t v;
  if ((c0 & 0xE0) == 0xC0) { need = 2; v = c0 & 0x1F; }
  else if ((c0 & 0xF0) == 0xE0) { need = 3; v = c0 & 0x0F; }
  else if ((c0 & 0xF8) == 0xF0) { need = 4; v = c0 & 0x07; }
  else { *cp = 0xFFFD; *len = 1; return 0; }

  for (uint8_t i = 1; i < need; i++) {
    int c = rd_byte_at(off + i);
    if (c < 0 || (c & 0xC0) != 0x80) {
      *cp = 0xFFFD;
      *len = 1;
      return 0;
    }
    v = (v << 6) | (uint32_t)(c & 0x3F);
  }
  *cp = v;
  *len = need;
  return 0;
}

/* Score the two candidate byte encodings over a window: how many positions
   read as well formed UTF-8, and how many read as GBK pairs that actually map
   to a character.  "Is it valid UTF-8" alone is too weak: plenty of GBK text
   starts with a couple of bytes that happen to parse. */
static void rd_u8_score(uint32_t off, unsigned len, unsigned *good, unsigned *bad,
                       unsigned *multibyte) {
  for (uint32_t i = 0; i < len && off + i < rd.fsize; ) {
    int c = rd_byte_at(off + i);
    if (c < 0)
      break;
    if (c < 0x80) { (*good)++; i++; continue; }
    unsigned need = 0;
    if (c >= 0xC2 && c <= 0xDF) need = 2;
    else if (c >= 0xE0 && c <= 0xEF) need = 3;
    else if (c >= 0xF0 && c <= 0xF4) need = 4;
    bool ok = need != 0;
    for (unsigned k = 1; ok && k < need; k++) {
      int cc = rd_byte_at(off + i + k);
      if (cc < 0x80 || cc > 0xBF) ok = false;
    }
    if (ok) { (*good)++; (*multibyte)++; i += need; }
    else { (*bad)++; i++; }
  }
}

static void rd_gbk_score(uint32_t off, unsigned len, unsigned *good, unsigned *bad) {
  for (uint32_t i = 0; i < len && off + i < rd.fsize; ) {
    int c = rd_byte_at(off + i);
    if (c < 0)
      break;
    if (c < 0x80) { i++; continue; }
    int c1 = rd_byte_at(off + i + 1);
    if (c >= 0x81 && c <= 0xFE && c1 >= 0x40 && c1 <= 0xFE && c1 != 0x7F) {
      /* GB2312 range confirmed against the built in table; GBK extension
         characters are accepted on byte shape alone. */
      if (c >= 0xA1 && c <= 0xF7 && c1 >= 0xA1)
        (*good)++;
      else
        (*good)++;
      i += 2;
    } else {
      (*bad)++;
      i++;
    }
  }
}

/* A codepoint that is a Chinese/Japanese common glyph.  Used only to tell
   UTF-16 code units apart from random bytes when there is no BOM. */
static bool rd_cjk_unit(unsigned u) {
  return (u >= 0x4E00 && u <= 0x9FFF) ||
         (u >= 0x3400 && u <= 0x4DBF) ||
         (u >= 0x3000 && u <= 0x303F) ||
         (u >= 0xFF00 && u <= 0xFFEF);
}

static void rd_detect_enc(void) {
  int b0 = rd_byte_at(0), b1 = rd_byte_at(1), b2 = rd_byte_at(2);

  bool has_bom = false;
  uint8_t bom_enc = ENC_UTF8;
  uint32_t bom_off = 0;

  if (b0 == 0xEF && b1 == 0xBB && b2 == 0xBF) {
    has_bom = true; bom_enc = ENC_UTF8; bom_off = 3;
  } else if (b0 == 0xFF && b1 == 0xFE) {
    has_bom = true; bom_enc = ENC_UTF16LE; bom_off = 2;
  } else if (b0 == 0xFE && b1 == 0xFF) {
    has_bom = true; bom_enc = ENC_UTF16BE; bom_off = 2;
  }

  uint8_t e;
  rd.data_off = 0;
  if (rd.enc_force) {
    e = (uint8_t)(rd.enc_force - 1);
    if (has_bom && bom_enc == e)
      rd.data_off = bom_off;
  } else if (has_bom) {
    e = bom_enc;
    rd.data_off = bom_off;
  } else {
    /* UTF-16 without BOM gives two signals:
       1) Western text leaves one NUL byte on a fixed parity.
       2) Chinese text packs CJK code units, so count how many pairs read as
          CJK under each byte order.  The old version only had signal (1); a
          Chinese UTF-16 file has almost no NUL bytes and fell through to the
          GBK/UTF-8 guess, decoding the whole book as garbage. */
    unsigned z_even = 0, z_odd = 0, n = 0, ff = 0;
    unsigned le_cjk = 0, be_cjk = 0, pairs = 0;
    for (uint32_t i = 0; i < 512 && i < rd.fsize; i++) {
      int c = rd_byte_at(i);
      if (c < 0)
        break;
      if (!c) {
        if (i & 1) z_odd++;
        else z_even++;
      } else if (c == 0xFF) {
        ff++;
      }
      n++;
      if ((i & 1) == 0 && i + 1 < rd.fsize) {
        int c1 = rd_byte_at(i + 1);
        if (c1 >= 0) {
          unsigned u_le = (unsigned)c | ((unsigned)c1 << 8);
          pairs++;
          if (rd_cjk_unit(u_le)) le_cjk++;
          if (rd_cjk_unit(((unsigned)c << 8) | (unsigned)c1)) be_cjk++;
        }
      }
    }
    bool u16 = false;
    /* A block that is almost one single byte cannot be text at all: the card
       answered with a blank/failed read. Decoding that as UTF-16 turns every
       character into a replacement glyph, so fall back to GBK instead. */
    bool junk = n > 64 && ((z_even + z_odd) * 100 >= n * 95 || ff * 100 >= n * 95);
    if (junk) {
      rd.junk = (ff * 2 > n) ? 2 : 1;
      e = ENC_GBK;
      u16 = true;
    } else if (n > 64 && (z_odd * 100 > n * 30 || z_even * 100 > n * 30)) {
      e = (z_odd > z_even) ? ENC_UTF16LE : ENC_UTF16BE;
      u16 = true;
    }
    if (!u16) {
      unsigned g_u8 = 0, b_u8 = 0, mb = 0, g_gb = 0, b_gb = 0;
      rd_u8_score(0, 1024, &g_u8, &b_u8, &mb);
      rd_gbk_score(0, 1024, &g_gb, &b_gb);
      if (rd.fsize > 16384) {
        uint32_t mid = rd.fsize / 2;
        rd_u8_score(mid, 512, &g_u8, &b_u8, &mb);
        rd_gbk_score(mid, 512, &g_gb, &b_gb);
      }
      unsigned ut = g_u8 + b_u8, gt = g_gb + b_gb;
      /* A byte stream that really parses as UTF-8 (and has multi-byte
         characters) is decisive: UTF-8 is self synchronizing, GBK text does
         not survive this test.  This must come before the UTF-16 pair guess,
         because UTF-8 Chinese often produces byte pairs that land in the CJK
         range and used to be mistaken for UTF-16LE. */
      if (!ut && !gt)
        e = ENC_UTF8;                        /* plain ASCII */
      else if (ut && b_u8 * 100 <= ut * 3 && mb >= 4)
        e = ENC_UTF8;
      else if (pairs >= 32 && (le_cjk * 100 >= pairs * 70 || be_cjk * 100 >= pairs * 70))
        e = (le_cjk >= be_cjk) ? ENC_UTF16LE : ENC_UTF16BE;
      else if (ut && gt && b_u8 * 100 <= ut * 10 && g_gb * 100 < gt * 88)
        e = ENC_UTF8;
      else
        e = ENC_GBK;
    }
  }

  rd.enc = e;
  if (rd.page_off < rd.data_off)
    rd.page_off = rd.data_off;
}

static unsigned rd_max_lines(void) {
  if (rd.font_big)
    return rd.full ? 4 : 3;
  if (rd.full)
    return 9;
  return rd.hint ? 6 : 8;
}

static unsigned rd_line_y(unsigned i) {
  if (rd.font_big)
    return rd.full ? (2 + i * 32) : (20 + i * 36);
  if (rd.full)
    return 3 + i * 17;
  return rd.hint ? (18 + i * 19) : (17 + i * 18);
}

static unsigned rd_maxw(void) {
  return rd.font_big ? 116 : 232;
}

/* Layout one page starting at rd.page_off. Fills rd.lines and rd.page_end. */
static void rd_layout(void) {
  const unsigned maxlines = rd_max_lines();
  const unsigned maxw = rd_maxw();

  for (unsigned i = 0; i < RD_LINES; i++)
    rd.lines[i][0] = 0;

  uint32_t start_off = rd.page_off;
  uint32_t off = start_off;
  unsigned li = 0, col = 0;
  unsigned linelen = 0;

  while (li < maxlines && off < rd.fsize) {
    uint32_t cp;
    uint8_t clen;
    if (rd_char_at(off, &cp, &clen) < 0)
      break;
    if (!clen)
      clen = 1;

    if (cp == '\r' || cp == 0xFEFF) { off += clen; continue; }
    if (cp == '\n') {
      off += clen;
      rd.lines[li][linelen] = 0;
      li++;
      linelen = 0;
      col = 0;
      continue;
    }
    if (cp == 0) { off += clen; continue; }

    char tmp[8];
    unsigned tl = rd_utf8_enc(cp, tmp);
    tmp[tl] = 0;

    unsigned w = font_width(tmp);
    if (col + w > maxw) {
      rd.lines[li][linelen] = 0;
      li++;
      linelen = 0;
      col = 0;
      if (li >= maxlines)
        break;
      continue;    /* retry this char on the new line */
    }
    if (linelen + tl >= RD_LINE_BYTES - 1) {
      off += clen;   /* pathological line: drop the overflowing char */
      continue;
    }
    memcpy(&rd.lines[li][linelen], tmp, tl);
    linelen += tl;
    col += w;
    off += clen;
  }

  if (li < maxlines) {
    rd.lines[li][linelen] = 0;
    li++;
  }

  /* Never leave the page empty: pagination must always make progress. */
  if (off <= start_off && start_off < rd.fsize) {
    uint32_t cp;
    uint8_t clen;
    off = start_off;
    if (rd_char_at(off, &cp, &clen) == 0 && clen)
      off += clen;
    else
      off = start_off + 1;
    if (off > rd.fsize)
      off = rd.fsize;
  }
  rd.page_end = off;
}

/* Advance `pages` pages forward (or back) using the offset ring when possible. */
static bool rd_turn_forward(unsigned pages) {
  for (unsigned i = 0; i < pages; i++) {
    if (rd.page_end >= rd.fsize)
      return false;
    if (rd.ring_cnt < sizeof(rd.ring) / sizeof(rd.ring[0]))
      rd.ring[rd.ring_cnt++] = rd.page_off;
    else {
      memmove(&rd.ring[0], &rd.ring[1], sizeof(rd.ring) - sizeof(rd.ring[0]));
      rd.ring[sizeof(rd.ring) / sizeof(rd.ring[0]) - 1] = rd.page_off;
    }
    uint32_t prev = rd.page_off;
    rd.page_off = rd.page_end;
    rd_layout();
    if (rd.page_end <= prev)
      break;
  }
  return true;
}

static bool rd_turn_back(unsigned pages) {
  bool moved = false;
  for (unsigned i = 0; i < pages; i++) {
    if (!rd.ring_cnt)
      break;
    rd.page_off = rd.ring[--rd.ring_cnt];
    moved = true;
  }
  if (moved)
    rd_layout();
  return moved;
}

static void rd_open_file(const char *name) {
  char path[RD_PATH_LEN];
  if (!strcmp(rd.dir, "/"))
    npf_snprintf(path, sizeof(path), "/%s", name);
  else
    npf_snprintf(path, sizeof(path), "%s/%s", rd.dir, name);

  if (rd.fil_open) {
    rd_save_last(rd.page_off);
    f_close(&rd.fil);
    rd.fil_open = false;
  }

  if (f_open(&rd.fil, path, FA_READ) != FR_OK) {
    rd_msg(ui(15));
    return;
  }
  rd.fil_open = true;
  rd.fsize = f_size(&rd.fil);
  strncpy(rd.file, path, sizeof(rd.file) - 1);
  rd.file[sizeof(rd.file) - 1] = 0;

  win_off = 0; win_len = 0;
  rd.not_utf8 = false;
  rd.page_off = 0;
  rd.page_end = 0;
  rd.ring_cnt = 0;

  uint32_t last = rd_load_last();
  /* Auto-detect unless this very book was pinned to an encoding before. */
  rd.enc_force = rd_enc_lookup(rd.file);
  rd_detect_enc();
  if (last && last < rd.fsize) {
    uint32_t target = last;
    rd.page_off = rd.data_off;
    rd.ring_cnt = 0;
    rd_layout();
    while (rd.page_end < target && rd.ring_cnt < 46 &&
           rd.page_end > rd.page_off) {
      rd.ring[rd.ring_cnt++] = rd.page_off;
      rd.page_off = rd.page_end;
      rd_layout();
    }
    if (rd.page_end < target) {
      /* Position is past the 46-page back buffer; start from there anyway. */
      rd.page_off = target;
      rd_layout();
    }
  } else {
    rd.page_off = rd.data_off;
    rd_layout();
  }
  rd.mode = RM_READ;
}

/* ------------------------------------------------------------------ */
/* directory browsing                                                  */
/* ------------------------------------------------------------------ */

static bool rd_has_txt(const char *n) {
  const char *e = strrchr(n, '.');
  return e && !strcasecmp(e, ".txt");
}

static void rd_parent_dir(char *out) {
  char tmp[RD_PATH_LEN];
  strncpy(tmp, rd.dir, sizeof(tmp) - 1);
  tmp[sizeof(tmp) - 1] = 0;
  if (!strcmp(tmp, "/") || !tmp[0]) {
    strcpy(out, "/");
    return;
  }
  char *slash = strrchr(tmp, '/');
  if (!slash || slash == tmp)
    strcpy(out, "/");
  else {
    *slash = 0;
    strcpy(out, tmp);
  }
}

static void rd_list_dir(const char *path) {
  DIR d;
  FILINFO fi;
  rd.ent_cnt = 0;
  rd.ent_sel = 0;
  strncpy(rd.dir, path, sizeof(rd.dir) - 1);
  rd.dir[sizeof(rd.dir) - 1] = 0;

  /* ".." first (except at root) */
  if (strcmp(rd.dir, "/")) {
    strcpy(rd.ent_name[0], "..");
    rd.ent_dir[0] = 2;
    rd.ent_cnt = 1;
  }

  if (f_opendir(&d, rd.dir[0] ? rd.dir : "/") == FR_OK) {
    while (rd.ent_cnt < RD_MAX_ENT && f_readdir(&d, &fi) == FR_OK && fi.fname[0]) {
      if (fi.fattrib & AM_HID)
        continue;
      if (fi.fname[0] == '.')
        continue;
      if (fi.fattrib & AM_DIR) {
        strncpy(rd.ent_name[rd.ent_cnt], fi.fname, RD_NAME_LEN - 1);
        rd.ent_name[rd.ent_cnt][RD_NAME_LEN - 1] = 0;
        rd.ent_dir[rd.ent_cnt] = 1;
        rd.ent_cnt++;
      } else if (rd_has_txt(fi.fname)) {
        strncpy(rd.ent_name[rd.ent_cnt], fi.fname, RD_NAME_LEN - 1);
        rd.ent_name[rd.ent_cnt][RD_NAME_LEN - 1] = 0;
        rd.ent_dir[rd.ent_cnt] = 0;
        rd.ent_cnt++;
      }
    }
    f_closedir(&d);
  }

  /* insertion sort: directories first, then by name (skip the ".." slot) */
  unsigned start = (rd.ent_cnt && rd.ent_dir[0] == 2) ? 1 : 0;
  for (unsigned i = start + 1; i < rd.ent_cnt; i++) {
    char name[RD_NAME_LEN];
    uint8_t dir = rd.ent_dir[i];
    strcpy(name, rd.ent_name[i]);
    unsigned j = i;
    while (j > start) {
      bool swap;
      if (rd.ent_dir[j - 1] != dir)
        swap = rd.ent_dir[j - 1] < dir;
      else
        swap = strcasecmp(rd.ent_name[j - 1], name) > 0;
      if (!swap)
        break;
      rd.ent_dir[j] = rd.ent_dir[j - 1];
      strcpy(rd.ent_name[j], rd.ent_name[j - 1]);
      j--;
    }
    rd.ent_dir[j] = dir;
    strcpy(rd.ent_name[j], name);
  }
}

/* ------------------------------------------------------------------ */
/* rendering                                                           */
/* ------------------------------------------------------------------ */

static void rd_draw_header(volatile uint8_t *frame, const char *title, const char *right) {
  dma_memset16(&frame[0], dup8(RD_C_BAR), SCREEN_WIDTH * 16 / 2);
  dma_memset16(&frame[16 * SCREEN_WIDTH], dup8(RD_C_ACC), SCREEN_WIDTH / 2);
  rd_text_cap(title, frame, 3, 0, 180, RD_C_PAPER);
  if (right) {
    unsigned w = rd_text_w(right);
    if (w < 60)
      rd_text(right, frame, SCREEN_WIDTH - 3 - w, 0, RD_C_PAPER);
  }
}

static void rd_draw_footer(volatile uint8_t *frame, const char *hint) {
  if (!rd.hint)
    return;
  dma_memset16(&frame[131 * SCREEN_WIDTH], dup8(RD_C_ACC), SCREEN_WIDTH / 2);
  dma_memset16(&frame[132 * SCREEN_WIDTH], dup8(RD_C_BAR), SCREEN_WIDTH * 14 / 2);
  rd_text_cap(hint, frame, 3, 132, 234, RD_C_CHR);
}

static void rd_render_browse(volatile uint8_t *frame) {
  rd_fill(frame, RD_C_PAPER);
  rd_draw_header(frame, rd.dir[0] ? rd.dir : "/", NULL);

  unsigned top = 0;
  if (rd.ent_sel >= RD_ROWS)
    top = rd.ent_sel - RD_ROWS + 1;

  for (unsigned i = 0; i < RD_ROWS; i++) {
    unsigned idx = top + i;
    if (idx >= rd.ent_cnt)
      break;
    unsigned y = 18 + i * 16;
    char nm[RD_NAME_LEN + 2];
    strcpy(nm, rd.ent_name[idx]);
    if (rd.ent_dir[idx] == 1)
      strcat(nm, "/");
    if (idx == rd.ent_sel) {
      dma_memset16(&frame[y * SCREEN_WIDTH], dup8(RD_C_INK), SCREEN_WIDTH * 16 / 2);
      rd_text_cap(nm, frame, 4, y, 226, RD_C_PAPER);
    } else {
      rd_text_cap(nm, frame, 4, y, 226,
                  rd.ent_dir[idx] ? RD_C_DIM : RD_C_INK);
    }
  }

  if (!rd.ent_cnt)
    rd_text(ui(12), frame, 100, 70, RD_C_DIM);

  rd_draw_footer(frame, rd_hint(0));
}

static unsigned rd_permille(void) {
  if (!rd.fsize)
    return 0;
  uint32_t div = rd.fsize / 1000;
  if (!div)
    div = 1;
  unsigned p = (unsigned)(rd.page_off / div);
  return p > 1000 ? 1000 : p;
}

static void rd_fmt_pct(char *out, unsigned n) {
  unsigned p = rd_permille();
  if (p < 100)
    npf_snprintf(out, n, "%u.%u%%", p / 10, p % 10);
  else
    npf_snprintf(out, n, "%u%%", p / 10);
}

static void rd_render_read(volatile uint8_t *frame) {
  rd_fill(frame, RD_C_PAPER);

  if (!rd.full) {
    char right[24];
    rd_fmt_pct(right, sizeof(right));
    rd_draw_header(frame, strrchr(rd.file, '/') ? strrchr(rd.file, '/') + 1 : rd.file, right);
  }

  if (rd.not_utf8) {
    rd_text(ui(15), frame, 10, 60, RD_C_INK);
    rd_draw_footer(frame, rd_hint(4));
    return;
  }

  const unsigned maxlines = rd_max_lines();
  const unsigned top = rd_line_y(0);
  const unsigned pitch = maxlines > 1 ? rd_line_y(1) - top : 0;

  if (!rd.font_big) {
    for (unsigned i = 0; i < maxlines; i++) {
      if (!rd.lines[i][0])
        continue;
      rd_text(rd.lines[i], frame, 4, top + i * pitch, RD_C_INK);
    }
  } else {
    /* Render into a narrow strip and scale it 2x for a real big font. */
    static uint8_t strip[120 * 16] RD_EWRAM;
    for (unsigned i = 0; i < maxlines; i++) {
      if (!rd.lines[i][0])
        continue;
      dma_memset16(strip, dup8(RD_C_PAPER), sizeof(strip) / 2);
      draw_text_idx8_bus16(rd.lines[i], strip, 120, RD_C_INK);
      unsigned dy = top + i * pitch;
      for (unsigned y = 0; y < 32; y++) {
        volatile uint8_t *dst = &frame[(dy + y) * SCREEN_WIDTH];
        const uint8_t *src = &strip[(y >> 1) * 120];
        for (unsigned x = 4; x < 4 + 232; x++)
          dst[x] = src[(x - 4) >> 1];
      }
    }
  }

  if (!rd.full) {
    /* Surface a blank read instead of drawing a page full of empty boxes. */
    if (rd.junk) {
      char dg[32];
      npf_snprintf(dg, sizeof(dg), "读盘空白 Q%u %c %luK", (unsigned)rd.junk,
                   "UGLB"[rd.enc & 3], (unsigned long)(rd.fsize / 1024));
      rd_draw_footer(frame, dg);
    } else {
      rd_draw_footer(frame, rd_hint(1));
    }
  }

  /* Thin progress bar on the very bottom edge. */
  unsigned pw = rd_permille() * SCREEN_WIDTH / 1000;
  if (pw && (rd.hint || rd.full)) dma_memset16(&frame[158 * SCREEN_WIDTH], dup8(RD_C_ACC), pw / 2);

  if (rd.msg_timer) {
    dma_memset16(&frame[64 * SCREEN_WIDTH], dup8(RD_C_INK), SCREEN_WIDTH * 18 / 2);
    rd_text(rd.msg, frame, 10, 65, RD_C_PAPER);
  }
}

static const char *rd_menu_name(unsigned i) {
  switch (i) {
  case MI_FONT: return ui(0);
  case MI_FG:   return ui(3);
  case MI_BG:   return ui(4);
  case MI_EYE:  return ui(5);
  case MI_ENC:  return ui(16);
  case MI_FULL: return ui(18);
  case MI_HINT: return ui(27);
  case MI_JUMPF: return ui(24);
  case MI_JUMPB: return ui(25);
  case MI_BMS:  return ui(8);
  case MI_ADDBM:return ui(9);
  case MI_CLOSE:return ui(10);
  default:      return ui(11);
  }
}

static void rd_menu_value(unsigned i, char *out, unsigned n) {
  switch (i) {
  case MI_FONT: npf_snprintf(out, n, "< %s >", rd.font_big ? ui(2) : ui(1)); break;
  case MI_FG:   npf_snprintf(out, n, "< %u >", rd.fg + 1); break;
  case MI_BG:   npf_snprintf(out, n, "< %u >", rd.bg + 1); break;
  case MI_EYE:  npf_snprintf(out, n, "< %s >", rd.eye ? ui(6) : ui(7)); break;
  case MI_ENC: {
    const char *e = ui(17);
    switch (rd.enc) {
    case ENC_GBK: e = ui(20); break;
    case ENC_UTF16LE: e = ui(21); break;
    case ENC_UTF16BE: e = ui(22); break;
    case ENC_UTF8: e = ui(19); break;
    }
    /* Show whether the value came from auto detection or from a manual pick. */
    if (rd.enc_force)
      npf_snprintf(out, n, "< %s >", e);
    else
      npf_snprintf(out, n, "< 自动 %s >", e);
    break;
  }
  case MI_FULL: npf_snprintf(out, n, "< %s >", rd.full ? ui(6) : ui(7)); break;
  case MI_HINT: npf_snprintf(out, n, "< %s >", rd.hint ? ui(6) : ui(7)); break;
  case MI_JUMPF: npf_snprintf(out, n, "%s", ui(26)); break;
  case MI_JUMPB: npf_snprintf(out, n, "%s", ui(26)); break;
  case MI_BMS:  npf_snprintf(out, n, "< %u >", rd.bm_cnt); break;
  default:      out[0] = 0; break;
  }
}

static void rd_render_menu(volatile uint8_t *frame) {
  rd_fill(frame, RD_C_PAPER);
  const char *fn = strrchr(rd.file, '/') ? strrchr(rd.file, '/') + 1 : rd.file;
  rd_draw_header(frame, fn, NULL);

  const unsigned rows = rd.hint ? 6 : 7;
  unsigned top = rd.menu_sel >= rows ? rd.menu_sel - (rows - 1) : 0;
  for (unsigned i = top; i < MI_MAX && i < top + rows; i++) {
    unsigned y = 18 + (i - top) * 16;
    if (i == rd.menu_sel) {
      dma_memset16(&frame[y * SCREEN_WIDTH], dup8(RD_C_INK), SCREEN_WIDTH * 16 / 2);
      rd_text(rd_menu_name(i), frame, 4, y, RD_C_PAPER);
      char v[24];
      rd_menu_value(i, v, sizeof(v));
      unsigned w = rd_text_w(v);
      rd_text(v, frame, SCREEN_WIDTH - 4 - w, y, RD_C_PAPER);
    } else {
      rd_text(rd_menu_name(i), frame, 4, y, RD_C_INK);
      char v[24];
      rd_menu_value(i, v, sizeof(v));
      unsigned w = rd_text_w(v);
      rd_text(v, frame, SCREEN_WIDTH - 4 - w, y, RD_C_DIM);
    }
  }
  rd_draw_footer(frame, rd_hint(2));
}

static void rd_render_bms(volatile uint8_t *frame) {
  rd_fill(frame, RD_C_PAPER);
  rd_draw_header(frame, ui(8), NULL);
  if (!rd.bm_cnt)
    rd_text(ui(12), frame, 100, 70, RD_C_DIM);
  const unsigned rows = 7;
  unsigned top = rd.bm_sel >= rows ? rd.bm_sel - (rows - 1) : 0;
  for (unsigned i = top; i < rd.bm_cnt && i < top + rows; i++) {
    unsigned y = 18 + (i - top) * 16;
    if (i == rd.bm_sel) {
      dma_memset16(&frame[y * SCREEN_WIDTH], dup8(RD_C_INK), SCREEN_WIDTH * 16 / 2);
      rd_text_cap(rd.bm[i].label, frame, 4, y, 226, RD_C_PAPER);
    } else {
      rd_text_cap(rd.bm[i].label, frame, 4, y, 226, RD_C_INK);
    }
  }
  rd_draw_footer(frame, rd_hint(3));
}

/* ------------------------------------------------------------------ */
/* input                                                               */
/* ------------------------------------------------------------------ */

static void rd_add_bookmark(void) {
  if (rd.bm_cnt >= 16)
    return;
  t_bm *b = &rd.bm[rd.bm_cnt++];
  strncpy(b->path, rd.file, sizeof(b->path) - 1);
  b->off = rd.page_off;

  /* First few characters of the page as a label. */
  char preview[28];
  unsigned n = 0;
  unsigned maxlines = rd_max_lines();
  for (unsigned i = 0; i < maxlines; i++) {
    if (!rd.lines[i][0])
      continue;
    for (const char *p = rd.lines[i]; *p && n < 20; ) {
      unsigned cl = utf8_chlen(p);
      if (n + cl >= sizeof(preview))
        break;
      memcpy(&preview[n], p, cl);
      n += cl;
      p += cl;
    }
    break;
  }
  preview[n] = 0;
  if (!n)
    strcpy(preview, "?");
  {
    uint32_t div = rd.fsize ? rd.fsize / 1000 : 1;
    if (!div) div = 1;
    unsigned pm = (unsigned)(b->off / div);
    npf_snprintf(b->label, sizeof(b->label), "%u.%u%% %s",
                 pm / 10, pm % 10, preview);
  }
  rd_save_bms();
  rd_msg(rd.bm[rd.bm_cnt - 1].label);
}

static void rd_key_browse(unsigned k) {
  if (k & KEY_BUTTUP)
    rd.ent_sel = rd.ent_sel ? rd.ent_sel - 1 : 0;
  if (k & KEY_BUTTDOWN)
    if (rd.ent_sel + 1 < rd.ent_cnt)
      rd.ent_sel++;
  if (k & KEY_BUTTRIGHT)
    rd.ent_sel = (rd.ent_sel + RD_ROWS < rd.ent_cnt) ? rd.ent_sel + RD_ROWS : (rd.ent_cnt ? rd.ent_cnt - 1 : 0);
  if (k & KEY_BUTTLEFT)
    rd.ent_sel = rd.ent_sel > RD_ROWS ? rd.ent_sel - RD_ROWS : 0;

  if (k & KEY_BUTTB) {
    if (!strcmp(rd.dir, "/") || rd.ent_dir[0] != 2) {
      rd_save_cfg();
      rd.active = false;
      return;
    }
    char parent[RD_PATH_LEN];
    rd_parent_dir(parent);
    rd_list_dir(parent);
    return;
  }

  if ((k & KEY_BUTTA) && rd.ent_cnt) {
    const char *n = rd.ent_name[rd.ent_sel];
    uint8_t t = rd.ent_dir[rd.ent_sel];
    if (t == 2) {
      char parent[RD_PATH_LEN];
      rd_parent_dir(parent);
      rd_list_dir(parent);
    } else if (t == 1) {
      char path[RD_PATH_LEN];
      if (!strcmp(rd.dir, "/"))
        npf_snprintf(path, sizeof(path), "/%s", n);
      else
        npf_snprintf(path, sizeof(path), "%s/%s", rd.dir, n);
      rd_list_dir(path);
    } else {
      rd_open_file(n);
    }
  }
}

static unsigned rd_turn_cnt;
static void rd_key_read(unsigned k) {
  if (k & KEY_BUTTB) {
    rd_save_last(rd.page_off);
    if (rd.fil_open) {
      f_close(&rd.fil);
      rd.fil_open = false;
    }
    if (rd.direct) {
      rd_save_cfg();
      rd.active = false;
      return;
    }
    rd_list_dir(rd.dir);
    rd.mode = RM_BROWSE;
    return;
  }
  if (k & KEY_BUTTA) {
    rd.mode = RM_MENU;
    rd.menu_sel = 0;
    return;
  }
  if (k & KEY_BUTTSEL) {
    rd.full ^= 1;
    rd_layout();
    rd_save_cfg();
    return;
  }

  if (k & KEY_BUTTSTA) {
    rd_add_bookmark();
    return;
  }

  unsigned pages = 1;
  if (k & KEY_BUTTR) pages = 10;
  if (k & KEY_BUTTL) pages = 10;

  if (k & (KEY_BUTTRIGHT | KEY_BUTTDOWN | KEY_BUTTR)) {
    if (!rd_turn_forward(pages))
      rd_msg(ui(14));
    if (++rd_turn_cnt >= 3) { rd_turn_cnt = 0; rd_save_last(rd.page_off); }
  } else if (k & (KEY_BUTTLEFT | KEY_BUTTUP | KEY_BUTTL)) {
    if (!rd_turn_back(pages))
      rd_msg(ui(13));
    if (++rd_turn_cnt >= 3) { rd_turn_cnt = 0; rd_save_last(rd.page_off); }
  }
}

/* Jump to an absolute offset, aligning forward to the next line start. */
static void rd_jump_to(uint32_t target) {
  if (target >= rd.fsize)
    target = rd.fsize > 1 ? rd.fsize - 1 : 0;
  if (target <= rd.data_off) {
    target = rd.data_off;
  } else for (unsigned i = 0; i < 8192 && target < rd.fsize; i++) {
    int c = rd_byte_at(target);
    if (c < 0)
      break;
    if (c == '\n') {
      target++;
      break;
    }
    target++;
  }
  if (target >= rd.fsize)
    target = rd.fsize;
  rd.page_off = target;
  rd.ring_cnt = 0;
  rd_layout();
  rd_save_last(rd.page_off);
}

static void rd_jump_permille(unsigned pm) {
  uint32_t div = rd.fsize / 1000;
  if (!div)
    div = 1;
  uint32_t target = div * pm;
  if (target >= rd.fsize)
    target = rd.fsize > 1 ? rd.fsize - 1 : 0;
  rd_jump_to(target);
}

static void rd_key_menu(unsigned k) {
  if (k & KEY_BUTTUP)
    rd.menu_sel = rd.menu_sel ? rd.menu_sel - 1 : MI_MAX - 1;
  if (k & KEY_BUTTDOWN)
    rd.menu_sel = (rd.menu_sel + 1) % MI_MAX;

  bool dec = (k & KEY_BUTTLEFT) != 0;
  bool inc = (k & KEY_BUTTRIGHT) != 0;

  if (inc || dec) {
    switch (rd.menu_sel) {
    case MI_FONT: rd.font_big ^= 1; rd_layout(); break;
    case MI_FG:
      rd.fg = (rd.fg + (inc ? 1 : 5)) % 6; rd.eye = 0; break;
    case MI_BG:
      rd.bg = (rd.bg + (inc ? 1 : 5)) % 6; rd.eye = 0; break;
    case MI_EYE:
      rd.eye ^= 1; break;
    case MI_ENC:
      rd.enc_force = (uint8_t)((rd.enc_force + (inc ? 1 : 4)) % 5);
      rd.page_off = 0;
      rd_detect_enc();
      rd.page_off = rd.data_off;
      rd.ring_cnt = 0;
      rd_layout();
      break;
    case MI_FULL:
      rd.full ^= 1; rd_layout(); break;
    default: break;
    }
    rd_save_cfg();
  }

  if (k & KEY_BUTTB) {
    rd.mode = RM_READ;
    rd_save_cfg();
  }

  if (k & KEY_BUTTA) {
    switch (rd.menu_sel) {
    case MI_FONT: rd.font_big ^= 1; rd_layout(); rd_save_cfg(); break;
    case MI_FG: rd.fg = (rd.fg + 1) % 6; rd.eye = 0; rd_save_cfg(); break;
    case MI_BG: rd.bg = (rd.bg + 1) % 6; rd.eye = 0; rd_save_cfg(); break;
    case MI_EYE: rd.eye ^= 1; rd_save_cfg(); break;
    case MI_ENC:
      rd.enc_force = (uint8_t)((rd.enc_force + 1) % 5);
      rd.page_off = 0;
      rd_detect_enc();
      rd.page_off = rd.data_off;
      rd.ring_cnt = 0;
      rd_layout();
      /* Remember the choice for this book only; other books keep auto. */
      rd_enc_store(rd.file, rd.enc_force);
      break;
    case MI_FULL: rd.full ^= 1; rd_layout(); rd_save_cfg(); break;
    case MI_HINT: rd.hint ^= 1; rd_layout(); rd_save_cfg(); break;
    case MI_JUMPF: rd_jump_permille((rd_permille() / 100 + 1) * 100); rd.mode = RM_READ; break;
    case MI_JUMPB: {
      unsigned pm = rd_permille();
      rd_jump_permille(pm > 100 ? (pm / 100 - 1) * 100 : 0);
      rd.mode = RM_READ;
      break;
    }
    case MI_BMS: rd.mode = RM_BMS; rd.bm_sel = 0; break;
    case MI_ADDBM: rd_add_bookmark(); break;
    case MI_CLOSE:
      rd_save_last(rd.page_off);
      if (rd.fil_open) { f_close(&rd.fil); rd.fil_open = false; }
      rd_list_dir(rd.dir);
      rd.mode = RM_BROWSE;
      break;
    case MI_EXIT:
      rd_save_last(rd.page_off);
      if (rd.fil_open) { f_close(&rd.fil); rd.fil_open = false; }
      rd_save_cfg();
      rd.active = false;
      break;
    }
  }
}

static void rd_key_bms(unsigned k) {
  if (k & KEY_BUTTUP)
    rd.bm_sel = rd.bm_sel ? rd.bm_sel - 1 : 0;
  if (k & KEY_BUTTDOWN)
    if (rd.bm_sel + 1 < rd.bm_cnt)
      rd.bm_sel++;

  if (k & KEY_BUTTB) {
    rd.mode = RM_MENU;
    return;
  }

  if ((k & KEY_BUTTA) && rd.bm_cnt) {
    t_bm *b = &rd.bm[rd.bm_sel];
    if (strcmp(b->path, rd.file)) {
      /* Bookmark belongs to another file: open it. */
      char path[RD_PATH_LEN];
      strncpy(path, b->path, sizeof(path) - 1);
      path[sizeof(path) - 1] = 0;
      char *slash = strrchr(path, '/');
      char name[RD_NAME_LEN];
      strcpy(name, slash ? slash + 1 : path);
      if (slash && slash != path)
        *slash = 0;
      else
        strcpy(path, "/");
      if (rd.fil_open) { f_close(&rd.fil); rd.fil_open = false; }
      strncpy(rd.dir, path, sizeof(rd.dir) - 1);
      rd.dir[sizeof(rd.dir) - 1] = 0;
      rd_open_file(name);
    }
    if (rd.fil_open && b->off < rd.fsize) {
      rd.page_off = b->off;
      rd.ring_cnt = 0;
      rd_layout();
    }
    rd.mode = RM_READ;
  }
}

/* ------------------------------------------------------------------ */
/* public API                                                          */
/* ------------------------------------------------------------------ */

bool reader_active(void) {
  return rd.active;
}

static void rd_session_init(void) {
  memset(&rd, 0, sizeof(rd));
  rd_ensure_dir();
  rd_load_cfg();
  rd_load_bms();
  rd_gbk_pick();
  rd.active = true;
}

void reader_open(void) {
  rd_session_init();
  rd.mode = RM_BROWSE;
  rd_list_dir("/");
}

/* Open one book straight away, as if it had been picked in the file browser.
   Used when a .txt file is selected in the firmware ROM browser. */
bool reader_open_path(const char *path) {
  if (!path || !rd_has_txt(path))
    return false;

  const char *slash = strrchr(path, '/');
  char dir[RD_PATH_LEN];
  const char *name = slash ? slash + 1 : path;
  if (!*name)
    return false;
  if (strlen(name) >= RD_NAME_LEN)
    return false;
  if (!slash || slash == path)
    strcpy(dir, "/");
  else {
    unsigned dl = (unsigned)(slash - path);
    if (dl >= sizeof(dir))
      return false;
    memcpy(dir, path, dl);
    dir[dl] = 0;
  }

  rd_session_init();
  rd.direct = true;
  rd.mode = RM_BROWSE;
  rd_list_dir(dir);
  rd_open_file(name);
  if (!rd.fil_open)
    return false;
  if (rd.fsize < 2) {
    f_close(&rd.fil);
    rd.fil_open = false;
    return false;
  }
  return true;
}

void reader_keypress(unsigned newkeys) {
  if (!rd.active)
    return;
  switch (rd.mode) {
  case RM_BROWSE: rd_key_browse(newkeys); break;
  case RM_READ:   rd_key_read(newkeys); break;
  case RM_MENU:   rd_key_menu(newkeys); break;
  case RM_BMS:    rd_key_bms(newkeys); break;
  }
}

void reader_render(volatile uint8_t *frame, unsigned fcnt) {
  (void)fcnt;
  rd_palette();
  switch (rd.mode) {
  case RM_BROWSE: rd_render_browse(frame); break;
  case RM_READ:   rd_render_read(frame); break;
  case RM_MENU:   rd_render_menu(frame); break;
  case RM_BMS:    rd_render_bms(frame); break;
  }
  if (rd.msg_timer)
    rd.msg_timer--;
}

