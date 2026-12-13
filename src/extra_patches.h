#ifndef EXTRA_PATCHES_H
#define EXTRA_PATCHES_H

#include <stdint.h>
#include <stdbool.h>
#include "patchengine.h"

// 按 (romsize, 采样哈希) 精确匹配随固件携带的适配记录。
bool extra_patch_lookup(const char *romfn, const uint8_t *header, unsigned romsize, t_patch *patch);

#endif
