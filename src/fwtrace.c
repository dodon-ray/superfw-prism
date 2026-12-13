/*
 * fwtrace.c —— FatFS 调用追踪层（只在 TRACE=1 构建里参与编译）
 *
 * 目的：任何一次「写文件失败」都能落到 /superfwlog.txt 里，写明是哪个调用、
 * 哪个路径、返回哪个 FRESULT，不需要再猜。
 *
 * 做法：ff.c 在 FWTRACE 构建里把 7 个公共函数改名成 fw_impl_*（宏改名，
 * 见 fatfs/ff.c 顶部的 guard）；本文件用原名重新实现它们，先调 fw_impl_*，
 * 拿到真实返回值后写日志。业务代码一行都不用改。
 * 不用链接器 --wrap：整树 -flto 时 LTO 会在链接前把调用直接解析到 f_open
 * 本体，--wrap 完全不生效（实测 43 处调用全部绕过），这一点已踩过。
 *
 * 关闭时（默认构建）本文件不进入编译，固件与基线逐字节一致。
 */
#ifdef FWTRACE

#include <stdint.h>
#include "common.h"
#include "gbahw.h"
#include "fatfs/ff.h"

FRESULT fw_impl_f_open(FIL *fp, const TCHAR *path, BYTE mode);
FRESULT fw_impl_f_write(FIL *fp, const void *buf, UINT btw, UINT *bw);
FRESULT fw_impl_f_sync(FIL *fp);
FRESULT fw_impl_f_close(FIL *fp);
FRESULT fw_impl_f_truncate(FIL *fp);
FRESULT fw_impl_f_rename(const TCHAR *from, const TCHAR *to);
FRESULT fw_impl_f_unlink(const TCHAR *path);

static volatile int in_trace;
static int trace_started;

// UTF-16 -> 可读 ASCII（非 ASCII 字符打 '?'，用于辨认路径足够）
static void path_to_ascii(char *dst, unsigned cap, const TCHAR *src) {
  unsigned i = 0;
  if (!src) { dst[0] = 0; return; }
  while (src[i] && i + 1 < cap) {
    dst[i] = (src[i] < 0x80) ? (char)src[i] : '?';
    i++;
  }
  dst[i] = 0;
}

static void mark_start(void) {
  if (trace_started)
    return;
  trace_started = 1;
  in_trace = 1;
  write_log("fwtrace", 0, "=== TRACE BUILD START ===");
  in_trace = 0;
}

FRESULT f_open(FIL *fp, const TCHAR *path, BYTE mode) {
  mark_start();
  FRESULT r = fw_impl_f_open(fp, path, mode);
  if (!in_trace) {
    char p[72];
    in_trace = 1;
    path_to_ascii(p, sizeof(p), path);
    write_log("f_open", 0, "%-40s mode=%02x -> %d", p, mode, r);
    in_trace = 0;
  }
  return r;
}

FRESULT f_write(FIL *fp, const void *buf, UINT btw, UINT *bw) {
  UINT bw_local = 0;
  FRESULT r = fw_impl_f_write(fp, buf, btw, bw ? bw : &bw_local);
  if (!in_trace) {
    in_trace = 1;
    write_log("f_write", 0, "fil=%08x btw=%u bw=%u -> %d",
              (unsigned)fp, btw, bw ? *bw : bw_local, r);
    in_trace = 0;
  }
  return r;
}

FRESULT f_sync(FIL *fp) {
  FRESULT r = fw_impl_f_sync(fp);
  if (!in_trace) {
    in_trace = 1;
    write_log("f_sync", 0, "fil=%08x -> %d", (unsigned)fp, r);
    in_trace = 0;
  }
  return r;
}

FRESULT f_close(FIL *fp) {
  FRESULT r = fw_impl_f_close(fp);
  if (!in_trace) {
    in_trace = 1;
    write_log("f_close", 0, "fil=%08x -> %d", (unsigned)fp, r);
    in_trace = 0;
  }
  return r;
}

FRESULT f_truncate(FIL *fp) {
  FRESULT r = fw_impl_f_truncate(fp);
  if (!in_trace) {
    in_trace = 1;
    write_log("f_truncate", 0, "fil=%08x -> %d", (unsigned)fp, r);
    in_trace = 0;
  }
  return r;
}

FRESULT f_rename(const TCHAR *from, const TCHAR *to) {
  FRESULT r = fw_impl_f_rename(from, to);
  if (!in_trace) {
    char a[40], b[40];
    in_trace = 1;
    path_to_ascii(a, sizeof(a), from);
    path_to_ascii(b, sizeof(b), to);
    write_log("f_rename", 0, "%s -> %s = %d", a, b, r);
    in_trace = 0;
  }
  return r;
}

FRESULT f_unlink(const TCHAR *path) {
  FRESULT r = fw_impl_f_unlink(path);
  if (!in_trace) {
    char p[72];
    in_trace = 1;
    path_to_ascii(p, sizeof(p), path);
    write_log("f_unlink", 0, "%s -> %d", p, r);
    in_trace = 0;
  }
  return r;
}

#endif /* FWTRACE */
