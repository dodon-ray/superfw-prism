/* Diablo GBA V1.1 save backend for SuperCard SRAM (in-place, 64KB bank) */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

#define SRAM ((volatile u8 *)0x0e000000)
#define MODE ((volatile u16 *)0x09fffffe)
#define MAGIC 0x36414744u
#define STATUS (*(volatile u32 *)0x020014fcu)
#define LASTREAD (*(volatile u32 *)0x020014f8u)
#define DEVID (*(volatile u32 *)0x02001504u)

static void sel(unsigned b)
{
	volatile u16 *wc = (volatile u16 *)0x04000204;
	u16 v = (u16)(0x0005u | ((b & 1u) << 3));
	*wc = (u16)((*wc & 0xfff3u) | 0x000cu);
	MODE[0] = 0xa55a;
	MODE[0] = 0xa55a;
	MODE[0] = v;
	MODE[0] = v;
}

static u32 rd32(unsigned o)
{
	return (u32)SRAM[o] | ((u32)SRAM[o + 1] << 8) | ((u32)SRAM[o + 2] << 16) | ((u32)SRAM[o + 3] << 24);
}

static void wr32(unsigned o, u32 v)
{
	SRAM[o] = (u8)v;
	SRAM[o + 1] = (u8)(v >> 8);
	SRAM[o + 2] = (u8)(v >> 16);
	SRAM[o + 3] = (u8)(v >> 24);
}

static u32 checksum(unsigned n)
{
	u32 h = 2166136261u;
	unsigned i;
	for (i = 4; i < 16; i++)
		h = (h ^ (u32)SRAM[i]) * 16777619u;
	for (i = 0; i < n; i++)
		h = (h ^ (u32)SRAM[32 + i]) * 16777619u;
	return h;
}

static int valid(unsigned n, unsigned v)
{
	return rd32(0) == MAGIC && rd32(4) == v && rd32(8) == n && rd32(16) == checksum(n);
}

static int newest(unsigned n, unsigned v)
{
	int a, b;
	u32 ga, gb;
	sel(0);
	a = valid(n, v);
	ga = rd32(12);
	sel(1);
	b = valid(n, v);
	gb = rd32(12);
	if (!a)
		return b ? 1 : -1;
	if (!b)
		return 0;
	return (gb - ga) && (gb - ga) < 0x80000000u ? 1 : 0;
}

__attribute__((section(".fn_empty")))
int flash_save_empty(void)
{
	unsigned i;
	sel(0);
	for (i = 0; i < 65536u; i++)
		if (SRAM[i] != 255)
			return 0;
	sel(1);
	for (i = 0; i < 65536u; i++)
		if (SRAM[i] != 255)
			return 0;
	sel(0);
	return 1;
}

__attribute__((section(".fn_read")))
int flash_save_read_range(void *out, unsigned n, unsigned v, unsigned offset, unsigned count)
{
	u8 *dst = (u8 *)out;
	int bank;
	unsigned i;
	if (n > 65504u || offset > n || count > n - offset)
		return 0;
	bank = newest(n, v);
	LASTREAD = (u32)(bank + 1);
	if (bank < 0) {
		sel(0);
		return 0;
	}
	sel((unsigned)bank);
	for (i = 0; i < count; i++)
		dst[i] = SRAM[32 + offset + i];
	sel(0);
	return 1;
}

/* patches: {u32 offset; u32 bytes; const void *data;} 12 bytes each */
__attribute__((section(".fn_patch")))
int flash_save_patch(unsigned n, unsigned v, const void *patches, unsigned count, int reset)
{
	u8 buf[256];
	u32 hash;
	u32 gen = 1;
	unsigned p, i, base, len;
	int src;
	STATUS = 1;
	if (n > 65504u)
		return 0;
	for (p = 0; p < count; p++) {
		const u32 *ph = (const u32 *)((const u8 *)patches + p * 12);
		if (ph[0] > n || ph[1] > n - ph[0])
			return 0;
	}
	DEVID = 0x09c2u;
	src = newest(n, v);
	if (src < 0)
		reset = 1;
	if (src >= 0) {
		sel((unsigned)src);
		gen = rd32(12) + 1;
	}
	sel(src < 0 ? 0u : (unsigned)(src ^ 1));
	STATUS = 2;
	for (i = 0; i < 65536u; i++)
		SRAM[i] = 255;
	wr32(4, v);
	wr32(8, n);
	wr32(12, gen);
	hash = 2166136261u;
	for (i = 4; i < 16; i++)
		hash = (hash ^ (u32)SRAM[i]) * 16777619u;
	for (base = 0; base < n; base += 256u) {
		len = n - base;
		if (len > 256u)
			len = 256u;
		if (src >= 0 && !reset) {
			sel((unsigned)src);
			for (i = 0; i < len; i++)
				buf[i] = SRAM[32 + base + i];
		} else {
			for (i = 0; i < len; i++)
				buf[i] = 0;
		}
		for (p = 0; p < count; p++) {
			const u32 *ph = (const u32 *)((const u8 *)patches + p * 12);
			const u8 *pd = (const u8 *)ph[2];
			unsigned po = ph[0], pb = ph[1];
			for (i = 0; i < len; i++) {
				unsigned off = base + i;
				if (off >= po && off - po < pb)
					buf[i] = pd[off - po];
			}
		}
		sel(src < 0 ? 0u : (unsigned)(src ^ 1));
		for (i = 0; i < len; i++) {
			u8 b = buf[i];
			STATUS = 10000u + base + i;
			SRAM[32 + base + i] = b;
			hash = (hash ^ (u32)b) * 16777619u;
		}
	}
	if (checksum(n) != hash) {
		sel(0);
		STATUS = 9;
		return 0;
	}
	wr32(16, hash);
	wr32(0, MAGIC);
	if (!valid(n, v)) {
		sel(0);
		STATUS = 10;
		return 0;
	}
	STATUS = 4;
	sel(0);
	return 1;
}
