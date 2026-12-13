#ifndef _READER_H_
#define _READER_H_

#include <stdint.h>
#include <stdbool.h>

// True while the reader owns the screen (menu rendering is bypassed).
bool reader_active(void);
// Opens the reader (called from the tools menu).
void reader_open(void);
// Opens one specific .txt file directly (called from the ROM/file browser).
// Returns false if the file could not be opened.
bool reader_open_path(const char *path);
// Key input while the reader is active.
void reader_keypress(unsigned newkeys);
// Renders one frame into the passed (back) framebuffer.
void reader_render(volatile uint8_t *frame, unsigned fcnt);
// Label shown in the tools list.

#endif
