lib_LTLIBRARIES       = libite.la

libite_la_CPPFLAGS    = -D_GNU_SOURCE
libite_la_CFLAGS      = -W -Wall -Wextra
libite_la_LDFLAGS     = $(AM_LDFLAGS) -version-info 10:0:5
libite_la_SOURCES     = chomp.c		copyfile.c			\
			conio.c		conio.h		dir.c		\
			erasef.c	fopenf.c	fremove.c	\
			fexist.c	fisdir.c			\
			fparseln.c	fsendfile.c			\
			ifconfig.c	lfile.c				\
			makepath.c	procval.c	progress.c	\
			pidfile.c	pidfilefn.c	popenf.c	\
			rsync.c						\
			strdupa.h	strndupa.h	strnlen.h	\
			strmatch.c	systemf.c	strtrim.c	\
			telnet.c	tempfile.c	truncatef.c	\
			touchf.c	yorn.c		which.c		\
			fgetkey.c	fslurp.c	path.c		\
			readn.c		rmrf.c		fdperm.c	\
			fopenp.c	fputq.c		ismnt.c		\
			pid.c		istrue.c	getuser.c	\
			memsz.c		dirempty.c	chownr.c	\
			lite.h		strlite.h			\
			queue.h		tree.h

## Needs fork()
if HAVE_FORK
libite_la_SOURCES    += runbg.c systemv.c
endif

## Only what the C library lacks, see liteconf.h
if !HAVE_STRLCPY
libite_la_SOURCES    += strlcpy.c
endif
if !HAVE_STRLCAT
libite_la_SOURCES    += strlcat.c
endif
if !HAVE_STRTONUM
libite_la_SOURCES    += strtonum.c
endif
if !HAVE_REALLOCARRAY
libite_la_SOURCES    += reallocarray.c
endif


## Distribute these header files in the <libite/...> namespace
pkgincludedir       = $(includedir)/libite
pkginclude_HEADERS  = lite.h queue.h conio.h tree.h strlite.h strdupa.h	\
		      strndupa.h strnlen.h
nodist_pkginclude_HEADERS = liteconf.h

pkgconfigdir        = $(libdir)/pkgconfig
pkgconfig_DATA      = libite.pc

## For compatibility with previous <lite/...> namespace
if COMPAT_SYMLINK
install-data-hook:
	link=$(DESTDIR)$(includedir)/lite;                   \
	if [ ! -f $$link ]; then                             \
		$(LN_S) libite $$link;                       \
	fi

uninstall-hook:
	link=$(shell readlink $(DESTDIR)$(includedir)/lite); \
	if [ "$$link" = "libite" ]; then                     \
		$(RM) $(DESTDIR)$(includedir)/lite;          \
	fi
endif
