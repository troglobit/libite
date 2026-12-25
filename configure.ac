AC_INIT(libite, 2.7.0-pre, https://github.com/troglobit/libite/issues)
AC_CONFIG_AUX_DIR(aux)
AM_INIT_AUTOMAKE([1.11 foreign dist-xz])
AM_SILENT_RULES([yes])

AC_CONFIG_SRCDIR(src/lite.h)
AC_CONFIG_HEADERS(config.h)
AC_CONFIG_FILES([Makefile doc/Makefile doc/Doxyfile example/Makefile src/Makefile src/libite.pc src/liteconf.h test/Makefile])
AC_CONFIG_MACRO_DIR([m4])

AC_PROG_CC
AC_PROG_INSTALL
m4_ifdef([AM_PROG_AR], [AM_PROG_AR])
LT_INIT

# No fork() on systems without an MMU, e.g., uClibc on ARMv7-M
AC_CHECK_FUNCS([fork])

# From *BSD, and these days in most C libraries.  We only build our own
# when the C library lacks them, and liteconf.h tells lite.h which.  The
# check is a link test, so it works when cross-compiling.  To override,
# e.g., ./configure ac_cv_func_strlcpy=no
AC_CHECK_FUNCS([strlcpy strlcat strtonum reallocarray])
AS_IF([test "x$ac_cv_func_strlcpy"      = "xyes"], [LITE_PROVIDES_STRLCPY=0],      [LITE_PROVIDES_STRLCPY=1])
AS_IF([test "x$ac_cv_func_strlcat"      = "xyes"], [LITE_PROVIDES_STRLCAT=0],      [LITE_PROVIDES_STRLCAT=1])
AS_IF([test "x$ac_cv_func_strtonum"     = "xyes"], [LITE_PROVIDES_STRTONUM=0],     [LITE_PROVIDES_STRTONUM=1])
AS_IF([test "x$ac_cv_func_reallocarray" = "xyes"], [LITE_PROVIDES_REALLOCARRAY=0], [LITE_PROVIDES_REALLOCARRAY=1])
AC_SUBST([LITE_PROVIDES_STRLCPY])
AC_SUBST([LITE_PROVIDES_STRLCAT])
AC_SUBST([LITE_PROVIDES_STRTONUM])
AC_SUBST([LITE_PROVIDES_REALLOCARRAY])

# Check for Doxygen and enable its features.
# For details, see m4/ax_prog_doxygen.m4 and
# http://www.bioinf.uni-freiburg.de/~mmann/HowTo/automake.html#doxygenSupport
DX_DOXYGEN_FEATURE(ON)
DX_DOT_FEATURE(OFF)
DX_CHI_FEATURE(OFF)
DX_RTF_FEATURE(OFF)
DX_XML_FEATURE(OFF)
DX_PDF_FEATURE(OFF)
DX_PS_FEATURE(OFF)
DX_CHM_FEATURE(OFF)
DX_HTML_FEATURE(ON)
DX_MAN_FEATURE(OFF)
DX_INIT_DOXYGEN(${PACKAGE_NAME}, [${top_builddir}/doc/Doxyfile], [${top_builddir}/doc])

AC_ARG_WITH([symlink],
        AS_HELP_STRING([--without-symlink], [Disable compat /usr/include/lite -> libite symlink]),,
	[with_symlink=yes])

AM_CONDITIONAL([ENABLE_DOXYGEN], [test "x${DX_FLAG_doc}"  = x1])
AM_CONDITIONAL([ENABLE_HTML],    [test "x${DX_FLAG_html}" = x1])
AM_CONDITIONAL([COMPAT_SYMLINK], [test "x$with_symlink"  != "xno"])
AM_CONDITIONAL([HAVE_FORK],      [test "x$ac_cv_func_fork" = "xyes"])
AM_CONDITIONAL([HAVE_STRLCPY],      [test "x$ac_cv_func_strlcpy"      = "xyes"])
AM_CONDITIONAL([HAVE_STRLCAT],      [test "x$ac_cv_func_strlcat"      = "xyes"])
AM_CONDITIONAL([HAVE_STRTONUM],     [test "x$ac_cv_func_strtonum"     = "xyes"])
AM_CONDITIONAL([HAVE_REALLOCARRAY], [test "x$ac_cv_func_reallocarray" = "xyes"])

AC_OUTPUT
