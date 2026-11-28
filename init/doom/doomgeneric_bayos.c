#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

#include "doomgeneric.h"
#include "doomkeys.h"
#include "../framebuffer.h"   /* fb_info_t; falls dort schon die externs stehen, unten löschen */

extern int fb_info(fb_info_t *i);
extern int fb_blit(uint32_t *out, uint64_t x, uint64_t y, uint64_t w, uint64_t h);
extern uint64_t ticks_ms(void);
extern uint64_t kb_set_raw(int raw);

static uint64_t fb_w, fb_h;
static uint64_t off_x, off_y;

static uint32_t *scaled;
static uint64_t dst_w, dst_h;
static uint32_t *xmap;

static void restore_console(void) {
	kb_set_raw(0);
	int fl = fcntl(0, F_GETFL);
	if (fl >= 0) { fcntl(0, F_SETFL, fl & ~O_NONBLOCK); }
}

void DG_Init(void) {
	fb_info_t info;
	fb_info(&info);
	fb_w = info.width;
	fb_h = info.height;

	dst_w = fb_w;
	dst_h = fb_h;

	scaled = malloc(dst_w * dst_h * sizeof(uint32_t));
	xmap = malloc(dst_w * sizeof(uint32_t));

	if (!scaled || !xmap) { exit(1); }

	for (uint64_t x = 0; x < dst_w; x++) {
		xmap[x] = (uint32_t)(x * DOOMGENERIC_RESX / dst_w);
	}

	int fl = fcntl(0, F_GETFL);
	if (fl >= 0) { fcntl(0, F_SETFL, fl | O_NONBLOCK); }
	kb_set_raw(1);
	atexit(restore_console);
}

void DG_DrawFrame(void) {
	for (uint64_t y = 0; y < dst_h; y++) {
		const uint32_t *src = (const uint32_t *)DG_ScreenBuffer
		                      + (y * DOOMGENERIC_RESY / dst_h) * DOOMGENERIC_RESX;
		uint32_t *dst = scaled + y * dst_w;
		for (uint64_t x = 0; x < dst_w; x++) {
			dst[x] = src[xmap[x]];
		}
	}

	fb_blit(scaled, off_x, off_y, dst_w, dst_h);

}

void DG_SleepMs(uint32_t ms) {
	usleep((useconds_t)ms * 1000);
}

uint32_t DG_GetTicksMs(void) {
	return (uint32_t)ticks_ms();
}

void DG_SetWindowTitle(const char *title) {
	(void)title;
}

/* Scancode Set 1 (physische Tastenposition, US-Layout) -> Doom-Key */
static const unsigned char sc_map[0x3A] = {
	[0x01] = KEY_ESCAPE,
	[0x02] = '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=',
	[0x0E] = KEY_BACKSPACE, KEY_TAB,
	[0x10] = 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']',
	[0x1C] = KEY_ENTER,
	[0x1D] = KEY_FIRE,                /* Strg = Feuer */
	[0x1E] = 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
	[0x2A] = KEY_RSHIFT,              /* Shift = Rennen */
	[0x2B] = '\\',
	[0x2C] = 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',
	[0x36] = KEY_RSHIFT,
	[0x38] = KEY_LALT,                /* Alt = Strafe */
	[0x39] = KEY_USE,                 /* Leertaste = Benutzen */
};

static unsigned char translate(uint8_t code, int ext) {
	if (ext) {
		switch (code) {
		case 0x48:
			return KEY_UPARROW;
		case 0x50:
			return KEY_DOWNARROW;
		case 0x4B:
			return KEY_LEFTARROW;
		case 0x4D:
			return KEY_RIGHTARROW;
		case 0x1D:
			return KEY_FIRE;
		case 0x38:
			return KEY_LALT;
		default:
			return 0;
		}
	}
	return code < sizeof(sc_map) ? sc_map[code] : 0;
}

int DG_GetKey(int *pressed, unsigned char *key) {
	static int ext = 0;
	uint8_t sc;

	while (read(0, &sc, 1) == 1) {
		if (sc == 0xE0) { ext = 1; continue; }
		if (sc == 0xE1) { ext = 0; continue; }

		unsigned char k = translate(sc & 0x7F, ext);
		ext = 0;
		if (!k) { continue; }

		*pressed = !(sc & 0x80);
		*key = k;
		return 1;
	}
	return 0;
}

int main(void) {
	static char *args[] = { "doom", "-iwad", "/doom1.wad", NULL };
	doomgeneric_Create(3, args);
	for (;;) { doomgeneric_Tick(); }
}
