/* Collection of frog DNA
 *
 * Copyright (c) 2008-2010  Claudio Matsuoka <cmatsuoka@gmail.com>
 * Copyright (c) 2008-2023  Joachim Wiberg <troglobit@gmail.com>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

/**
 * Collection of frog DNA
 * @file lite.h
 * @author Claudio Matsuoka (2008-2010)
 * @author Joachim Wiberg (2008-2023)
 * @copyright MIT License
 *
 * The latest version of this manual and the libite (-lite) software
 * library are available at https://github.com/troglobit/libite/
 */

/**
 * @defgroup file     Files and Directories
 * @brief Copy, move, create, remove, and check files and directories, and
 * parse simple line based files.
 *
 * @defgroup procval  Reading and Writing Values
 * @brief Read and write strings and integers in one go, e.g., files in /proc
 * and /sys.
 *
 * @defgroup str      Strings
 * @brief Trim, match, convert, and safely copy strings.
 *
 * @defgroup proc     Processes
 * @brief PID files and running other programs.
 *
 * @defgroup term     Terminal
 * @brief Screen control, progress bars, and yes-or-no prompts.
 *
 * @defgroup net      Networking
 * @brief Interface setup and a small telnet client.
 *
 * @defgroup misc     Macros and Memory
 * @brief Bit and array helper macros, and reallocarray().
 */

#ifdef __cplusplus
extern "C"
{
#endif

#ifndef LIBITE_LITE_H_
#define LIBITE_LITE_H_

#include <errno.h>
#include <fcntl.h>     /* Definition of AT_* constants for utimensat() */
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>    /* uint8_t, uint16_t, uint32_t, INT32_MAX, etc. */
#include <stdlib.h>    /* reallocarray(), when the C library has it */
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/param.h> /* MAX(), isset(), setbit(), TRUE, FALSE, et consortes. :-) */
#include <unistd.h>
#include "strlite.h"

/**
 * @addtogroup file
 * @{
 */

/*
 * fparseln() specific operation flags.
 */
#define FPARSELN_UNESCESC	0x01	/**< Remove escape preceding an escaped comment. */
#define FPARSELN_UNESCCONT	0x02	/**< Remove escape preceding an escaped continuation. */
#define FPARSELN_UNESCCOMM	0x04	/**< Remove escape preceding an escaped escape. */
#define FPARSELN_UNESCREST	0x08	/**< Remove escape preceding any other character. */
#define FPARSELN_UNESCALL	0x0f	/**< All of the above. */

/*
 * copyfile() and rsync() option flags
 */
#define LITE_FOPT_RSYNC_DELETE  0x01	/**< Prune files from destination that are not in source */
#define LITE_FOPT_COPYFILE_SYM  0x01	/**< Recreate symlink or follow to copy target */
#define LITE_FOPT_KEEP_MTIME    0x02	/**< Preserve modification time */
#define LITE_FOPT_RSYNC_LINKS   0x04	/**< Recreate symlinks to files instead of copying their target */
#define LITE_FOPT_NOSUID        0x08	/**< Clear the set-user-ID and set-group-ID bits on the copy */
#define LITE_FOPT_NOFOLLOW      0x10	/**< Fail if the destination is a symlink, do not write through it */
#define LITE_FOPT_RSYNC_DIRLINKS 0x20	/**< With ::LITE_FOPT_RSYNC_LINKS, also recreate symlinks to directories */

/** @} */

/** Progress callback for copyfilecb(), return non-zero to cancel the copy */
typedef int (*copyfile_cb_t)(size_t done, size_t total, void *arg);

typedef struct lfile lfile_t;		/**< Opqaue context struct for lfile APIs */
typedef struct sdbuf sdbuf_t;		/**< Opqaue context struct for telnet APIs */

char   *chomp      (char *str);
char   *unquote    (char *str);

int     erasef     (const char *fmt, ...) __attribute__ ((format (printf, 1, 2)));
	
char   *fparseln   (FILE *, size_t *, size_t *, const char[3], int);

int     fexist     (const char *file);
int     fexistf    (const char *fmt, ...) __attribute__ ((format (printf, 1, 2)));;
int     fisdir     (const char *path);
int     ismnt      (const char *file, const char *dir, const char *opt);
int     fismnt     (const char *dir);
const char *basenm (const char *path);
int     paste      (char *buf, size_t len, const char *dir, const char *file);
int     dirlen     (const char *path);
char   *dirnm      (char *buf, size_t len, const char *path);
int     below      (const char *path, const char *dir);
int     is_dir_empty(const char *path);
int     rmrf       (const char *path);
int     rmcontents (const char *path);
int     chownr     (const char *path, uid_t uid, gid_t gid);
int     fdperm     (int fd, mode_t mode, uid_t uid, gid_t gid);
int     dirperm    (const char *path, mode_t mode, uid_t uid, gid_t gid);

FILE   *vfopenf    (const char *mode, const char *fmt, va_list ap);
FILE   *fopenf     (const char *mode, const char *fmt, ...) __attribute__ ((format (printf, 2, 3)));
FILE   *fopenp     (const char *path, mode_t mode, const char *group);
FILE   *fopenfp    (mode_t mode, const char *group, const char *fmt, ...) __attribute__ ((format (printf, 3, 4)));
int     fputq      (const char *str, FILE *fp);
int     fputsq     (const char *str, FILE *fp);
int     fputqw     (const char *str, FILE *fp);
int     fremove    (const char *fmt, ...) __attribute__ ((format (printf, 1, 2)));
FILE   *tempfile   (void);
ssize_t copyfile   (const char *src, const char *dst, int len, int opt);
ssize_t copyfilecb (const char *src, const char *dst, int len, int opt, copyfile_cb_t cb, void *arg);
int     movefile   (const char *src, const char *dst);
int     fcopyfile  (FILE *src, FILE *dst);
ssize_t fsendfile  (FILE *src, FILE *dst, size_t len);
int     truncatef  (off_t length, const char *fmt, ...) __attribute__ ((format (printf, 2, 3)));
ssize_t readn      (int fd, void *buf, size_t len);
ssize_t writen     (int fd, const void *buf, size_t len);
char   *vfslurp    (size_t *lenp, const char *fmt, va_list ap);
char   *fslurp     (size_t *lenp, const char *fmt, ...) __attribute__ ((format (printf, 2, 3)));

char   *vreadsnf   (char *line, size_t len, const char *fmt, va_list ap);
char   *readsnf    (char *line, size_t len, const char *fmt, ...);
int     writesf    (const char *str, const char *mode, const char *fmt, ...);

int     vreadllf   (long long *value, const char *fmt, va_list ap);
int     readllf    (long long *value, const char *fmt, ...);
int     readdf     (int *value, const char *fmt, ...);
int     writellf   (long long value, const char *mode, const char *fmt, ...);
int     writedf    (int value, const char *mode, const char *fmt, ...);

int     ifconfig   (const char *ifname, const char *addr, const char *mask, int up);

lfile_t*lfopen     (const char *file, const char *sep);
void    lfclose    (lfile_t *lf);
char   *lftok      (lfile_t *lf);
char   *lfgetkey   (lfile_t *lf, const char *key);
int     lfgetint   (lfile_t *lf, const char *key);
int     fgetint    (const char *file, const char *sep, const char *key);
char   *fgetkey    (const char *file, const char *key);
char   *fgetval    (const char *line, const char *key, const char *sep);

int     fmkpath    (mode_t mode, const char *fmt, ...) __attribute__ ((format (printf, 2, 3)));
int     mkpath     (const char *dir, mode_t mode);
int     makepath   (const char *dir);
int     mkparent   (const char *path, mode_t mode);

int     dir        (const char *dir, const char *type, int (*filter) (const char *file), char ***list, int strip);
int     rsync      (char *src, char *dst, int opt,  int (*filter) (const char *file));

FILE   *popenf     (const char *type, const char *fmt, ...) __attribute__ ((format (printf, 2, 3)));

int     pidfile       (const char *basename);
int     pidfile_signal(const char *pidfile, int signal);
pid_t   pidfile_read  (const char *pidfile);
pid_t   pidfile_poll  (const char *pidfile);
int     getuser    (const char *username, char **home);
int     getgroup   (const char *group);
int     pid_alive     (pid_t pid);
char   *pid_getnm  (pid_t pid, char *name, size_t len);

#if LITE_PROVIDES_REALLOCARRAY	/* See liteconf.h */
void   *reallocarray(void *optr, size_t nmemb, size_t size);
#endif

void    progress       (int percent, int max_width);
void    progress_simple(int percent);

int     runbg          (char *const cmd[], int delay); /* needs fork() */
int     fsystemv       (char **args, FILE *in, FILE *out, FILE *err); /* needs fork() */
int     systemv        (char **args);                             /* needs fork() */
int     systemv_silent (char **args);                             /* needs fork() */
int     systemf        (const char *fmt, ...) __attribute__ ((format (printf, 1, 2)));

sdbuf_t*telnet_open    (int addr, short port);
int     telnet_close   (sdbuf_t *ctx);
int     telnet_expect  (sdbuf_t *ctx, char *script[], FILE *output);
int     telnet_session (int addr, short port, char *script[], FILE *output);

int     touchf         (const char *fmt, ...) __attribute__ ((format (printf, 1, 2)));

int     rawgetch   (void);
int     yorn       (const char *fmt, ...) __attribute__ ((format (printf, 1, 2)));

char   *which      (const char *cmd);
int     whichp     (const char *cmd);

/**
 * @addtogroup file
 * @{
 */

#ifndef touch
#include <sys/stat.h>		/* utimensat() */
#include <sys/time.h>		/* utimensat() on *BSD */
/**
 * Create a file, ignoring errors for already existing files
 * @param path  Path to file to create.
 *
 * @returns POSIX OK(0), or non-zero on error.
 */
static inline int touch(const char *path)
{
	int fd;

	if (utimensat(AT_FDCWD, path, NULL, 0)) {
		if (errno != ENOENT)
			return -1;
		fd = creat(path, S_IRUSR|S_IWUSR|S_IRGRP|S_IROTH);
		if (fd < 0)
			return -1;
		close(fd);
	}
	return 0;
}
#endif
#ifndef makedir
/**
 * Create a directory, ignoring errors for already existing files
 * @param path  Path to directory to create.
 *
 * @returns POSIX OK(0), or non-zero on error.
 */
static inline int makedir(const char *path, mode_t mode)
{
	if (mkdir(path, mode) && errno != EEXIST)
		return -1;
	return 0;
}
#endif
#ifndef makefifo
/**
 * Create a FIFO, ignoring errors for already existing files
 * @param path  Path to FIFO to create.
 *
 * @returns POSIX OK(0), or non-zero on error.
 */
static inline int makefifo(const char *path, mode_t mode)
{
	if (mkfifo(path, mode) && errno != EEXIST)
		return -1;
	return 0;
}
#endif
#ifndef erase
/**
 * Remove a file, ignoring errors for missing files
 * @param path  Path to file to remove.
 *
 * @returns POSIX OK(0), or non-zero on error.
 */
static inline int erase(const char *path)
{
	if (remove(path) && errno != ENOENT)
		return -1;
	return 0;
}
#endif

#ifndef chardev
# define chardev(x,m,maj,min) mknod((x), S_IFCHR|(m), makedev((maj),(min)))
#endif
#ifndef blkdev
# define blkdev(x,m,maj,min) mknod((x), S_IFBLK|(m), makedev((maj),(min)))
#endif

#ifndef S_ISEXEC
# define S_ISEXEC(m) (((m) & S_IXUSR) == S_IXUSR)
#endif

/** @} */

/**
 * @addtogroup misc
 * @{
 */

/* Unline isset(), setbit() et al, these work with integers/shorts/longwords/etc. */
#ifndef ISCLR
#define ISCLR(word,bit)   ((word &   (1 << (bit)) ? 0 : 1)) /**< Is bit cleared in word? */
#endif
#ifndef ISSET
#define ISSET(word,bit)   ((word &   (1 << (bit)) ? 1 : 0)) /**< Is bit set in word? */
#endif
#ifndef ISOTHER
#define ISOTHER(word,bit) ((word &  ~(1 << (bit)) ? 1 : 0)) /**< Is any other bit set? */
#endif
#ifndef SETBIT
#define SETBIT(word,bit)   (word |=  (1 << (bit)))          /**< Set bit in word. */
#endif
#ifndef CLRBIT
#define CLRBIT(word,bit)   (word &= ~(1 << (bit)))          /**< Clear bit in word. */
#endif

/* From The Practice of Programming, by Kernighan and Pike */
#ifndef NELEMS
#define NELEMS(array) (sizeof(array) / sizeof(array[0]))    /**< Number of elements in array. */
#endif

/** @} */

/**
 * Does directory end with a slash?
 * @ingroup file
 * @param dir  Path string to check.
 *
 * @returns @c TRUE(1) or @c FALSE(0)
 */
static inline int fisslashdir(const char *dir)
{
   if (!dir)
	   return 0;

   if (strlen(dir) > 0)
	   return dir[strlen(dir) - 1] == '/';

   return 0;
}

/* Compat */
#define copy_filep(src, dst)        fcopyfile(src, dst)
#define pidfile_read_pid(file)      pidfile_read(file)
#define signal_pidfile(file, signo) pidfile_signal(file, signo)

#endif /* LIBITE_LITE_H_ */

#ifdef __cplusplus
}
#endif

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */

