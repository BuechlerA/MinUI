// anim.h: the animated menu for MinUI (included once, by minui.c).
//
// - the selection pill glides and resizes between rows
// - the list scrolls smoothly instead of jumping a row/page at a time
// - rows fade and slide in, one after another, when a folder opens
// - a large, faint console silhouette sits behind the list and crossfades when the system changes
//
// Ideas from minlaunch (github.com/BuechlerA/minlaunch). Everything draws in software onto
// MinUI's 16-bit screen, so it works the same with SDL 1.2 (device) and SDL 2 (macOS preview).

#ifndef MINUI_ANIM_H
#define MINUI_ANIM_H

#include <math.h>
#include <string.h>
#include <time.h>

#define ANIM_CONSOLES_PATH RES_PATH "/consoles"
#define ANIM_LOG_FLAG USERDATA_PATH "/enable-anim-log" // empty file: log frame times to ANIM_LOG_PATH
#define ANIM_LOG_PATH USERDATA_PATH "/logs/anim.txt"   // appended to (minui.txt is replaced at every start)

///////////////////////////////////////
// timing

static unsigned long anim_now;     // ms, this frame
static unsigned long anim_drawn;   // ms, last frame that was drawn
static unsigned long anim_gap;     // ms since the last drawn frame, raw (for the log)
static float anim_dt = 16;         // ms since the last drawn frame, for motion
static int anim_busy;              // something is still moving: draw another frame

static float clampf(float v, float lo, float hi) { return v<lo ? lo : v>hi ? hi : v; }
static float ease_out(float t) { t = clampf(t, 0, 1); float u = 1 - t; return 1 - u*u*u; }

// Call once per drawn frame, before drawing.
static void anim_frame(unsigned long now) {
	anim_now = now;
	// after an idle stretch the first frame counts as one normal frame, so nothing jumps
	anim_gap = anim_drawn ? now - anim_drawn : 0;
	anim_dt = (anim_drawn && anim_gap <= 50) ? (float)anim_gap : 16;
	anim_drawn = now;
	anim_busy = 0;
}

// 0..1 progress of an animation that started at t0 and lasts dur ms.
static float anim_since(unsigned long t0, float dur) {
	float p = (float)(anim_now - t0) / dur;
	if (p < 1) anim_busy = 1;
	return clampf(p, 0, 1);
}

// Glides v toward `to`, tau = time constant in ms.
static float anim_approach(float v, float to, float tau, float eps) {
	v = to + (v - to) * expf(-anim_dt / tau);
	if (fabsf(v - to) < eps) return to;
	anim_busy = 1;
	return v;
}

///////////////////////////////////////
// blending onto the 16-bit (RGB565) screen

static int anim_is565(SDL_Surface* s) {
	return s->format->BytesPerPixel==2 && s->format->Rshift==11 && s->format->Gshift==5 && s->format->Bshift==0;
}

// Clips a w*h box at (*x,*y) to dst's clip rect. Returns 0 if nothing is left; *sx,*sy = skipped px.
static int anim_clip(SDL_Surface* dst, int* x, int* y, int* w, int* h, int* sx, int* sy) {
	SDL_Rect c = dst->clip_rect;
	*sx = *sy = 0;
	if (*x < c.x) { *sx = c.x - *x; *w -= *sx; *x = c.x; }
	if (*y < c.y) { *sy = c.y - *y; *h -= *sy; *y = c.y; }
	if (*x + *w > c.x + c.w) *w = c.x + c.w - *x;
	if (*y + *h > c.y + c.h) *h = c.y + c.h - *y;
	return *w > 0 && *h > 0;
}

// Blends one RGB565 pixel toward (r,g,b) by a/256.
static inline uint16_t anim_mix565(uint16_t d, int r, int g, int b, int a) {
	int dr = (d >> 11) & 0x1f, dg = (d >> 5) & 0x3f, db = d & 0x1f;
	dr = (dr << 3) | (dr >> 2); dg = (dg << 2) | (dg >> 4); db = (db << 3) | (db >> 2);
	dr += ((r - dr) * a) >> 8;
	dg += ((g - dg) * a) >> 8;
	db += ((b - db) * a) >> 8;
	return (uint16_t)(((dr >> 3) << 11) | ((dg >> 2) << 5) | (db >> 3));
}

// Blits a 32-bit surface with per-pixel alpha (eg. TTF_RenderUTF8_Blended) at (x,y),
// times a global alpha 0..255. src_w limits the width used (0 = all).
static void anim_blitText(SDL_Surface* src, int src_w, SDL_Surface* dst, int x, int y, int alpha) {
	if (!src || alpha <= 0) return;
	int w = src->w, h = src->h, sx, sy;
	if (src_w > 0 && src_w < w) w = src_w;
	if (src->format->BytesPerPixel!=4 || !anim_is565(dst)) {
		// unexpected formats: plain blit, no fade
		SDL_BlitSurface(src, &(SDL_Rect){0,0,w,h}, dst, &(SDL_Rect){x,y});
		return;
	}
	if (!anim_clip(dst, &x, &y, &w, &h, &sx, &sy)) return;
	SDL_PixelFormat* f = src->format;
	int ga = alpha >= 255 ? 256 : alpha;
	if (SDL_MUSTLOCK(src)) SDL_LockSurface(src);
	if (SDL_MUSTLOCK(dst)) SDL_LockSurface(dst);
	for (int j = 0; j < h; j++) {
		uint32_t* s = (uint32_t*)((uint8_t*)src->pixels + (sy + j) * src->pitch) + sx;
		uint16_t* d = (uint16_t*)((uint8_t*)dst->pixels + (y + j) * dst->pitch) + x;
		for (int i = 0; i < w; i++) {
			uint32_t p = s[i];
			int a = (int)((p & f->Amask) >> f->Ashift);
			if (!a) continue;
			a = (a * ga) >> 8;
			if (a >= 255) a = 256;
			if (!a) continue;
			d[i] = anim_mix565(d[i], (p >> f->Rshift) & 0xff, (p >> f->Gshift) & 0xff, (p >> f->Bshift) & 0xff, a);
		}
	}
	if (SDL_MUSTLOCK(dst)) SDL_UnlockSurface(dst);
	if (SDL_MUSTLOCK(src)) SDL_UnlockSurface(src);
}

// Blends white through an 8-bit coverage mask at (x,y), times alpha 0..255.
static void anim_blitMask(const uint8_t* mask, int mw, int mh, SDL_Surface* dst, int x, int y, int alpha) {
	if (!mask || alpha <= 0 || !anim_is565(dst)) return;
	int w = mw, h = mh, sx, sy;
	if (!anim_clip(dst, &x, &y, &w, &h, &sx, &sy)) return;
	if (SDL_MUSTLOCK(dst)) SDL_LockSurface(dst);
	for (int j = 0; j < h; j++) {
		const uint8_t* m = mask + (sy + j) * mw + sx;
		uint16_t* d = (uint16_t*)((uint8_t*)dst->pixels + (y + j) * dst->pitch) + x;
		for (int i = 0; i < w; i++) {
			if (!m[i]) continue;
			d[i] = anim_mix565(d[i], 255, 255, 255, (m[i] * alpha) >> 8);
		}
	}
	if (SDL_MUSTLOCK(dst)) SDL_UnlockSurface(dst);
}

///////////////////////////////////////
// text cache: rows that only move are not rendered again

#define ANIM_TEXT_CACHE 32
typedef struct { TTF_Font* font; char text[256]; uint32_t color; SDL_Surface* surf; unsigned long used; } AnimText;
static AnimText anim_texts[ANIM_TEXT_CACHE];
static unsigned long anim_text_clock;

static SDL_Surface* anim_text(TTF_Font* font, const char* text, SDL_Color c) {
	uint32_t key = (c.r << 16) | (c.g << 8) | c.b;
	AnimText* slot = &anim_texts[0];
	for (int i = 0; i < ANIM_TEXT_CACHE; i++) {
		AnimText* t = &anim_texts[i];
		if (t->surf && t->font==font && t->color==key && !strcmp(t->text, text)) {
			t->used = ++anim_text_clock;
			return t->surf;
		}
		if (!t->surf || t->used < slot->used) slot = t; // empty or least recently used
	}
	if (slot->surf) SDL_FreeSurface(slot->surf);
	slot->surf = TTF_RenderUTF8_Blended(font, text, c);
	slot->font = font;
	slot->color = key;
	snprintf(slot->text, sizeof(slot->text), "%s", text);
	slot->used = ++anim_text_clock;
	return slot->surf;
}

static void anim_textFlush(void) {
	for (int i = 0; i < ANIM_TEXT_CACHE; i++) {
		if (anim_texts[i].surf) SDL_FreeSurface(anim_texts[i].surf);
		anim_texts[i].surf = NULL;
	}
}

///////////////////////////////////////
// console silhouettes (/.system/res/consoles/<TAG>.png, made by tools/make-consoles.sh)

#define ANIM_ART_MAX 48
#define ANIM_ART_ALPHA 34 // of 255: faint, so the list stays readable
typedef struct { char key[32]; uint8_t* mask; int w, h; } AnimArt;
static AnimArt anim_arts[ANIM_ART_MAX];
static int anim_art_count;

// The coverage mask for a key, loaded on first use (NULL = no art for it).
static AnimArt* anim_art(const char* key) {
	if (!key[0]) return NULL;
	for (int i = 0; i < anim_art_count; i++) {
		if (!strcmp(anim_arts[i].key, key)) return anim_arts[i].mask ? &anim_arts[i] : NULL;
	}
	if (anim_art_count >= ANIM_ART_MAX) return NULL;
	AnimArt* a = &anim_arts[anim_art_count++];
	snprintf(a->key, sizeof(a->key), "%s", key);
	a->mask = NULL;

	char path[MAX_PATH];
	snprintf(path, sizeof(path), "%s/%s.png", ANIM_CONSOLES_PATH, key);
	if (!exists(path)) return NULL;
	SDL_Surface* s = IMG_Load(path);
	if (!s) return NULL;
	if (s->format->BytesPerPixel==4 && s->format->Amask) {
		a->mask = malloc(s->w * s->h);
		if (a->mask) {
			a->w = s->w;
			a->h = s->h;
			if (SDL_MUSTLOCK(s)) SDL_LockSurface(s);
			for (int j = 0; j < s->h; j++) {
				uint32_t* p = (uint32_t*)((uint8_t*)s->pixels + j * s->pitch);
				for (int i = 0; i < s->w; i++) a->mask[j * s->w + i] = (p[i] & s->format->Amask) >> s->format->Ashift;
			}
			if (SDL_MUSTLOCK(s)) SDL_UnlockSurface(s);
		}
	}
	SDL_FreeSurface(s);
	return a->mask ? a : NULL;
}

static char anim_wm[2][32];         // [0] current key, [1] the one fading out
static unsigned long anim_wm_t0;

static void anim_setWatermark(const char* key) {
	if (!strcmp(key, anim_wm[0])) return;
	snprintf(anim_wm[1], sizeof(anim_wm[1]), "%s", anim_wm[0]);
	snprintf(anim_wm[0], sizeof(anim_wm[0]), "%s", key);
	anim_wm_t0 = anim_now;
}

// The console, large and tilted, cropped by the screen's bottom-right corner.
static void anim_drawWatermark(SDL_Surface* screen) {
	float e = ease_out(anim_since(anim_wm_t0, 420));
	for (int k = 1; k >= 0; k--) {
		float a = k==0 ? e : 1 - e;
		if (a <= 0) continue;
		AnimArt* art = anim_art(anim_wm[k]);
		if (!art) continue;
		float slide = k==0 ? (1 - e) * SCALE1(26) : -e * SCALE1(16);
		int x = screen->w - art->w + art->w * 16 / 100 + (int)slide;
		int y = screen->h - art->h + art->h * 14 / 100;
		anim_blitMask(art->mask, art->w, art->h, screen, x, y, (int)(a * ANIM_ART_ALPHA));
	}
}

// The art key for the current screen: the selected system in the main list, the system of the
// selected game in Recently Played and Collections, otherwise the system of the open folder.
static void anim_watermarkKey(Directory* dir, int depth, char* out, int out_size) {
	char tag[MAX_PATH];
	char* path = dir->path;
	Entry* sel = dir->entries->count ? dir->entries->items[dir->selected] : NULL;
	int listing = depth==1 || exactMatch(path, FAUX_RECENT_PATH) || prefixMatch(COLLECTIONS_PATH, path);
	if (listing && sel) path = sel->path;

	out[0] = '\0';
	if (exactMatch(path, FAUX_RECENT_PATH)) snprintf(out, out_size, "_recent");
	else if (prefixMatch(COLLECTIONS_PATH, path)) snprintf(out, out_size, "_collections");
	else if (prefixMatch(SDCARD_PATH "/Tools", path)) snprintf(out, out_size, "_tools");
	else if (prefixMatch(ROMS_PATH "/", path)) {
		getEmuName(path, tag);
		snprintf(out, out_size, "%s", tag);
	}
}

///////////////////////////////////////
// list motion

typedef struct {
	char path[MAX_PATH]; // which folder these values belong to
	int depth;
	int ready;
	float pos;           // selected row, as it glides
	float top;           // first visible row, as it glides
	float w;             // pill width in px
	unsigned long enter; // when the folder's rows started sliding in
} AnimList;
static AnimList anim_list;

// Updates the glide toward the folder's selection. Returns the row slide-in start time.
static void anim_updateList(Directory* dir, int depth, float pill_w) {
	AnimList* l = &anim_list;
	if (depth!=l->depth || strcmp(dir->path, l->path)) {
		snprintf(l->path, sizeof(l->path), "%s", dir->path);
		l->depth = depth;
		l->ready = 0;
		l->enter = anim_now;
	}
	float sel = (float)dir->selected, top = (float)dir->start;
	if (!l->ready) {
		l->pos = sel;
		l->top = top;
		l->w = pill_w;
		l->ready = 1;
	}
	// long jumps (wrapping around, paging through a big list) glide over one page at most
	float page = (float)MAIN_ROW_COUNT;
	if (l->top < top - page) l->top = top - page;
	if (l->top > top + page) l->top = top + page;
	if (l->pos < sel - page) l->pos = sel - page;
	if (l->pos > sel + page) l->pos = sel + page;

	// same time constant for both: when the list scrolls, the pill holds its row while the rows move under it
	l->pos = anim_approach(l->pos, sel, 60, 0.002f);
	l->top = anim_approach(l->top, top, 60, 0.002f);
	l->w = anim_approach(l->w, pill_w, 70, 0.5f);
}

///////////////////////////////////////
// optional frame-time log (touch /.userdata/miyoomini/enable-anim-log)
//
// One line per burst of animation (a glide, a scroll, a folder opening), appended to logs/anim.txt
// and flushed right away, eg.
//   12:03:41  Game Boy Advance  24 frames / 402 ms  draw avg 4.2 max 7 ms  gap max 17 ms  late 0
// draw = work per frame before the flip; gap = time between shown frames; late = gaps over 20 ms (missed 60 fps).

static int anim_log = -1;
static FILE* anim_log_file;
static int anim_log_on;            // inside a burst
static int anim_log_n, anim_log_late;
static unsigned long anim_log_t0, anim_log_sum, anim_log_max, anim_log_gap;
static char anim_log_where[64];    // the list the burst started in

static void anim_logOpen(void) {
	anim_log = exists(ANIM_LOG_FLAG);
	if (!anim_log) return;
	anim_log_file = fopen(ANIM_LOG_PATH, "a");
	if (!anim_log_file) { anim_log = 0; return; }
	time_t t = time(NULL);
	char when[32];
	strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", localtime(&t));
	fprintf(anim_log_file, "\n--- MinUI started %s ---\n", when);
	fflush(anim_log_file);
}

// Call after drawing each frame, before the flip, with the ms spent so far this frame.
static void anim_logFrame(unsigned long draw_ms) {
	if (anim_log==-1) anim_logOpen();
	if (!anim_log) return;
	if (!anim_log_on) {
		if (!anim_busy) return;
		anim_log_on = 1;
		anim_log_t0 = anim_now;
		anim_log_n = anim_log_late = 0;
		anim_log_sum = anim_log_max = anim_log_gap = 0;
		char name[MAX_PATH];
		char* slash = strrchr(anim_list.path, '/');
		if (anim_list.depth<=1) snprintf(name, sizeof(name), "main list");
		else if (prefixMatch(SDCARD_PATH "/Tools", anim_list.path)) snprintf(name, sizeof(name), "Tools");
		else snprintf(name, sizeof(name), "%s", slash ? slash + 1 : anim_list.path);
		char* trimmed = name;
		trimSortingMeta(&trimmed);
		snprintf(anim_log_where, sizeof(anim_log_where), "%s", trimmed);
	}
	else if (anim_gap) { // the first frame's gap is the idle time before it, not a frame time
		if (anim_gap > anim_log_gap) anim_log_gap = anim_gap;
		if (anim_gap > 20) anim_log_late++;
	}
	anim_log_n++;
	anim_log_sum += draw_ms;
	if (draw_ms > anim_log_max) anim_log_max = draw_ms;
	if (anim_busy) return;

	// settled: one line for the burst
	time_t t = time(NULL);
	char when[16];
	strftime(when, sizeof(when), "%H:%M:%S", localtime(&t));
	fprintf(anim_log_file, "%s  %-28.28s %3d frames / %4lu ms  draw avg %4.1f max %3lu ms  gap max %3lu ms  late %d\n",
		when, anim_log_where, anim_log_n, anim_now - anim_log_t0, anim_log_sum / (float)anim_log_n, anim_log_max, anim_log_gap, anim_log_late);
	fflush(anim_log_file);
	anim_log_on = 0;
}

static void anim_quit(void) {
	if (anim_log_file) fclose(anim_log_file);
	anim_log_file = NULL;
	anim_textFlush();
	for (int i = 0; i < anim_art_count; i++) free(anim_arts[i].mask);
	anim_art_count = 0;
}

#endif
