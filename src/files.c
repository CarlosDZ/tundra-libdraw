#include "internal.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#endif

#define CONF_SIZE_MAX (1 << 20)
#define PATH_MAX_UTF16 4096

int draw_absolute(const char *p) {
#ifdef _WIN32
	if ((p[0] == '\\' || p[0] == '/') && (p[1] == '\\' || p[1] == '/'))
		return 1;
	return ((p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z')) &&
	       p[1] == ':' && (p[2] == '\\' || p[2] == '/');
#else
	return p[0] == '/';
#endif
}

int draw_user_dir(char *buf, size_t n) {
#ifdef _WIN32
	const wchar_t *app = _wgetenv(L"APPDATA");
	char dir[3 * PATH_MAX_UTF16];
	int r;

	if (!app || !*app ||
	    WideCharToMultiByte(CP_UTF8, 0, app, -1, dir, (int)sizeof(dir), NULL,
	                        NULL) <= 0 ||
	    !draw_absolute(dir))
		return -1;
	r = snprintf(buf, n, "%s%ctundra", dir, DRAW_SEP);
#else
	const char *home = getenv("HOME");
	int r;

	if (!home || !draw_absolute(home))
		return -1;
	r = snprintf(buf, n, "%s/.config/tundra", home);
#endif
	return r < 0 || (size_t)r >= n ? -1 : 0;
}

static int draw_open(const char *path) {
#ifdef _WIN32
	wchar_t w[PATH_MAX_UTF16];

	if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, w,
	                         PATH_MAX_UTF16)) {
		errno =
		    GetLastError() == ERROR_INSUFFICIENT_BUFFER ? ENAMETOOLONG : EINVAL;
		return -1;
	}
	return _wopen(w, _O_RDONLY | _O_BINARY);
#else
	return open(path, O_RDONLY | O_CLOEXEC);
#endif
}

int draw_read_file(const char *path, size_t max, char **text, size_t *len,
                   char err[DRAW_ERR_MAX]) {
	struct stat st;
	char *buf;
	size_t got = 0;
	int fd;

	*text = NULL;
	*len = 0;
	if ((fd = draw_open(path)) < 0) {
		if (errno == ENOENT || errno == ENOTDIR)
			return 0;
		snprintf(err, DRAW_ERR_MAX, "%.200s: %.100s", path, strerror(errno));
		return -1;
	}
	if (fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_size < 0 ||
	    (size_t)st.st_size > max) {
		snprintf(err, DRAW_ERR_MAX, "%.200s: not a file of up to %zu MiB", path,
		         max >> 20);
		close(fd);
		return -1;
	}
	if (!(buf = malloc((size_t)st.st_size + 1))) {
		snprintf(err, DRAW_ERR_MAX, "out of memory");
		close(fd);
		return -1;
	}
	while (got < (size_t)st.st_size) {
		long n =
		    (long)read(fd, buf + got, (unsigned)((size_t)st.st_size - got));

		if (n < 0 && errno == EINTR)
			continue;
		if (n < 0) {
			snprintf(err, DRAW_ERR_MAX, "%.200s: %.100s", path,
			         strerror(errno));
			free(buf);
			close(fd);
			return -1;
		}
		if (!n)
			break;
		got += (size_t)n;
	}
	close(fd);
	buf[got] = 0;
	*text = buf;
	*len = got;
	return 0;
}

int draw_read_conf(const char *dir, const char *name, char **text, size_t *len,
                   char err[DRAW_ERR_MAX]) {
	char path[4096];
	int r = snprintf(path, sizeof(path), "%s%c%s", dir, DRAW_SEP, name);

	*text = NULL;
	*len = 0;
	if (r < 0 || (size_t)r >= sizeof(path)) {
		snprintf(err, DRAW_ERR_MAX, "%.150s%c%.40s: path too long", dir,
		         DRAW_SEP, name);
		return -1;
	}
	return draw_read_file(path, CONF_SIZE_MAX, text, len, err);
}
