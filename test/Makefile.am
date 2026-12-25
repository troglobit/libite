# Ignore warnings about unused result, in e.g. write()
AM_CFLAGS       = -W -Wall -Wextra -Wno-unused-result
AM_CPPFLAGS     = -D_GNU_SOURCE -I$(top_builddir)/src
AM_LDFLAGS      = -L../src/ ../src/libite.la -static

EXTRA_DIST      = check.h data/fexist/dir/.placeholder data/fexist/executable
EXTRA_DIST     += data/fexist/link data/fexist/regular data/lfile/fstab
EXTRA_DIST     += data/lfile/group data/lfile/passwd data/lfile/protocols
EXTRA_DIST     += data/lfile/services data/which/executable
EXTRA_DIST     += data/which/executable-link data/which/regular
EXTRA_DIST     += data/fgetkey/os-release

CLEANFILES      = *~ *.trs *.log data.stamp

# The tests look for their data in the current directory.  Link it in
# once, before any test runs, so parallel tests do not race to do it.
check_DATA      = data.stamp

data.stamp:
	[ -d data ] || $(LN_S) $(srcdir)/data data
	touch $@

$(TEST_LOGS): data.stamp

clean-local:
	-find -type l -name data -exec rm {} \;

TESTS           =
TESTS          += chomp
TESTS          += chownr
TESTS          += copyfile
TESTS          += copyfilecb
TESTS          += fcopyfile
TESTS          += copyfile-symlink
TESTS          += copyfile-same
TESTS          += copyfile-nosuid
TESTS          += copyfile-nofollow
TESTS          += movefile
TESTS          += dir
TESTS          += dirempty
TESTS          += fdperm
TESTS          += fexist
TESTS          += fgetkey
TESTS          += fisdir
TESTS          += getkey
TESTS          += getuser
TESTS          += ismnt
TESTS          += istrue
TESTS          += fopenf
TESTS          += fopenp
TESTS          += fputq
TESTS          += fsendfile
TESTS          += fslurp
TESTS          += lfile
TESTS          += makepath
TESTS          += memsz
TESTS          += mkparent
TESTS          += path
TESTS          += pid
TESTS          += pidfile
TESTS          += printhdr
TESTS          += procval
TESTS          += progress
TESTS          += rawgetch
TESTS          += rmrf
TESTS          += rsync
TESTS          += rsync-long
TESTS          += rsync-dirlinks
TESTS          += rsync-mkdir
TESTS          += str
TESTS          += strmatch
TESTS          += systemf
TESTS          += touch
TESTS          += tempfile
TESTS          += which

## Need fork()
if HAVE_FORK
TESTS          += readn
TESTS          += runbg
TESTS          += systemv
TESTS          += yorn
endif

check_PROGRAMS  = $(TESTS)
copyfile_symlink_SOURCES = copyfile-symlink.c
copyfile_same_SOURCES    = copyfile-same.c
copyfile_nosuid_SOURCES  = copyfile-nosuid.c
copyfile_nofollow_SOURCES = copyfile-nofollow.c
rsync_long_SOURCES       = rsync-long.c
rsync_dirlinks_SOURCES   = rsync-dirlinks.c
rsync_mkdir_SOURCES      = rsync-mkdir.c
