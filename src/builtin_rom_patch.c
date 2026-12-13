#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "common.h"
#include "builtin_diablo_payload.h"
#include "builtin_diablo11_payload.h"

// Firmware-side compatibility profile for Diablo GBA (zh 0.9.7.x).
// The SD file is left untouched; all edits land in the SDRAM ROM image.
//
// 老版暗黑的存档后端是 Flash 状态机，SD 直跑时它往 0x0E000000 发 Flash 命令，
// 结果整局白屏。这里把这一整块换成一份已知可用的 SRAM 后端（从社区 SRAM
// 修复版原样搬过来，1256 字节，起始地址一致，内部字面池/分支无需重定位）。
// 只在这块区域还是老版原始字节时才替换，避免动到别的改版。

static void w32(uint8_t *rom, unsigned off, uint32_t v) {
  *(volatile uint16_t*)(rom + off)     = (uint16_t)(v & 0xFFFF);
  *(volatile uint16_t*)(rom + off + 2) = (uint16_t)(v >> 16);
}

// 老 Flash 后端在 0x66FD0 的开头（简中原版 / 简中WC版 一致）
static const uint8_t old_backend_head[12] = {
  0xf0,0xb5,0x86,0xb0,0x07,0x20,0x40,0x06,0x00,0x24,0x01,0x21
};

// ---- Diablo V1.1 (upstream 0.9.7.8) ----
// 该版存档后端已重写（不再位于 0x66FD0），且同时面向 FLASH1M 与 EZ4。
// 做法：整块替换三个导出入口（empty / read_range / patch），跳到自己编译的
// SuperCard SRAM 驱动（64KB bank），驱动放在 ROM 末尾的空洞里。
static const uint8_t v11_backend_head[12] = {
  0xf0,0xb5,0x86,0xb0,0x07,0x20,0x40,0x06,0x00,0x24,0x01,0x21
};

static void put_jump(uint8_t *rom, unsigned at, uint32_t target) {
  *(volatile uint32_t*)(rom + at)     = 0x00004B00u;          // ldr r3,[pc,#0]
  *(volatile uint32_t*)(rom + at + 4) = target;
}

static void patch_veneer(uint8_t *rom, uint32_t old_target, uint32_t new_target) {
  unsigned off;
  for (off = 0x20000; off + 8 <= 0x200000; off += 4) {
    if (*(volatile uint32_t*)(rom + off) != old_target)
      continue;
    uint32_t p = *(volatile uint32_t*)(rom + off - 8);
    uint32_t q = *(volatile uint32_t*)(rom + off - 4);
    if ((q == 0xE12FFF1Cu && p == 0xE59FC000u) || q == 0xE51FF004u)
      *(volatile uint32_t*)(rom + off) = new_target;
  }
}

static bool patch_diablo11(uint8_t *rom, unsigned romsize) {
  if (romsize < DIABLO11_BLOB_SIZE + 0x70000u)
    return false;
  unsigned off;
  for (off = 0x60000; off + DIABLO11_BLOB_SIZE < 0x90000; off += 2) {
    if (memcmp(rom + off, v11_backend_head, sizeof(v11_backend_head)) != 0)
      continue;
    // 三个入口相对位置与序言校验，避免误伤别的改版
    if (!(rom[off + 0x80] == 0xf0 && rom[off + 0x81] == 0xb5))
      continue;
    if (!(rom[off + 0x1B8] == 0xf0 && rom[off + 0x1B9] == 0xb5))
      continue;
    memcpy(rom + off, diablo11_blob, DIABLO11_BLOB_SIZE);
    return true;
  }
  return false;
}

bool builtin_rom_patch(uint8_t *rom, unsigned romsize) {
  if (romsize < (32u << 20))
    return false;

  // 1) WAITCNT 写入值 0x4317 -> 0x4000（已是 0x4000 的改版不动）
  const volatile uint32_t *sig = (const volatile uint32_t*)(rom + 0x17F68);
  bool wc_stock = (sig[0] == 0xE3A00017u && sig[2] == 0xE3800C43u);
  if (wc_stock) {
    w32(rom, 0x17F68, 0xE3A00901u);   // mov r0, #0x4000
    w32(rom, 0x17F70, 0xE1A00000u);   // nop
  }

  // 2) 只替换存档后端这一整块；已经是修好版或别的改版就原样不动
  if (memcmp(rom + 0x66FD0, old_backend_head, sizeof(old_backend_head)) != 0)
    return patch_diablo11(rom, romsize) || wc_stock;

  memcpy(rom + (DIABLO_BACKEND_ADDR - GBA_ROM_BASE),
         diablo_backend, DIABLO_BACKEND_SIZE);
  return true;
}
