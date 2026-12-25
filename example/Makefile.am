# Not installed, built to keep the example working with the library
AM_CFLAGS       = -W -Wall -Wextra
AM_CPPFLAGS     = -D_GNU_SOURCE -I$(top_srcdir)/src -I$(top_builddir)/src
LDADD           = ../src/libite.la

## Needs fork(), for systemv()
if HAVE_FORK
noinst_PROGRAMS = lc
endif
EXTRA_DIST      = lc.c
