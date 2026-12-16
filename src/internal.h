#ifndef TDRAW_INTERNAL_H
#define TDRAW_INTERNAL_H

#include <pixman.h>
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#define TDRAW_API
#define DRAW_SEP '\\'
#define DRAW_SYS_DIR NULL
#else
#define TDRAW_API __attribute__((visibility("default")))
#define DRAW_SEP '/'
#define DRAW_SYS_DIR TDRAW_CONF_DIR
#endif

#define TDRAW_NOMEM -1
#define TDRAW_USAGE -2

const char *draw_decode(const uint8_t *data, size_t len, uint32_t **px, int *w,
                        int *h);

#define DRAW_ERR_MAX 320

int draw_absolute(const char *path);
int draw_user_dir(char *buf, size_t n);

int draw_read_file(const char *path, size_t max, char **text, size_t *len,
                   char err[DRAW_ERR_MAX]);

int draw_read_conf(const char *dir, const char *name, char **text, size_t *len,
                   char err[DRAW_ERR_MAX]);

struct tdraw_canvas {
	pixman_image_t *img;
	int w, h;
};

int draw_scaled(struct tdraw_canvas *c, pixman_image_t *src, int w, int h,
                int x, int y, int scale, int flip);

static inline pixman_color_t tdraw_color(uint32_t argb) {
	uint32_t a = argb >> 24;
	pixman_color_t c = {
	    .red = (uint16_t)(((argb >> 16 & 0xff) * a * 257 + 127) / 255),
	    .green = (uint16_t)(((argb >> 8 & 0xff) * a * 257 + 127) / 255),
	    .blue = (uint16_t)(((argb & 0xff) * a * 257 + 127) / 255),
	    .alpha = (uint16_t)(a * 257),
	};

	return c;
}

#endif
