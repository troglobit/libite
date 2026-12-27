API Documentation
=================


Important Note
--------------

When using functions like `makepath()` and `makefifo()`, make sure your
`umask()` is correct so you do not accidentally create files and
directories accessible to other users than intended.  Functions that
take a mode, like `mkpath()`, apply it as given, whatever the umask.


Files and Directories
---------------------

Copy, move, create, remove, and check files and directories, and
parse simple line based files.

- `blkdev(dev)`

  Create block device

- `chardev(dev)`

  Create character device

- `erase(path)`

  Erase file/directory with `remove()`.  Errors on `stderr`

- `erasef(fmt, ...)`

  Like `erase()` but takes a formatted printf-like string as argument.

- `makedir(path)`

  Create directory, like `mkdir()`.  Errors on `stderr`

- `makefifo(path)`

  Create a FIFO, like `mkfifo()`.  Errors on `stderr`

- `touch(path)`

  Create a file, or update mtime.  Errors on `stderr`

- `touchf(fmt, ...)`

  Like `touch()` but takes a formatted printf-like string as argument.

- `S_ISEXEC(mode_t m)`

  Mysteriously missing from GLIBC

- `basenm(path)`

  Like `basename()`, but never modifies its argument.  Returns a pointer
  to what follows the last slash in `path`, which is the empty string
  if `path` ends with a slash.

  > **Note:** the copies in Infix returned `NULL` for a path ending
  > with a slash.  Finit's version crashed on a `NULL` path, here the
  > result is `NULL`.

- `below(path, dir)`

  Check if `path` is `dir`, or below it.  Compares whole components, so
  `/dev/shm` is below `/dev`, but `/devices` is not.  Only the strings
  are compared, nothing is looked up in the file system.

  > **Note:** this is `below()` from Finit, and replaces `path_within()`
  > in Infix.  An empty `dir` matched every absolute path in both, now
  > it matches nothing, so check the result of `getenv()` and the like
  > before the call.  `NULL` crashed in Finit, now it gives 0.  In Finit
  > a relative `dir` of one character matched too much, `ab` was below
  > `a`.

- `chownr(path, uid, gid)`

  Change owner of a file or directory tree, like `chown -R`.  Use -1 to
  keep the owner or the group.  Symlinks are never followed, the link
  itself is changed.  If something cannot be changed the rest is still
  done, and the first error is returned.

  Hard links are changed like other files.  On a tree where an untrusted
  user can create files, rely on the `fs.protected_hardlinks` sysctl, or
  do not use this function.

  > **Note:** in Finit a failure to change something was logged and
  > the result was still 0.  Now nothing is logged and a failure gives
  > -1 with `errno` set.  With a uid or gid of -1 it called `lchown()`
  > on every file, now only on those where the other one differs.

- `copyfile(src, dst, len, opt)`

  Like the shell `cp(1)` and `dd(1),`, can also copy symlinks and
  preserve the mtime of the source file.  The opt argument can be
  a mask of:
  
  - `LITE_FOPT_COPYFILE_SYM (0x01)`
  - `LITE_FOPT_KEEP_MTIME   (0x02)`
  - `LITE_FOPT_NOSUID       (0x08)`
  - `LITE_FOPT_NOFOLLOW     (0x10)`
  
  The copy gets the mode of the source.  When root does the copying
  that includes the set-user-ID and set-group-ID bits, for other users
  the kernel clears them as the copy is written.  With
  `LITE_FOPT_NOSUID` they are always cleared, which is what to use for
  files that are not known beforehand.
  
  A symlink at the destination is followed, so the copy ends up in the
  file it points to.  With `LITE_FOPT_NOFOLLOW` the copy fails instead,
  with `ELOOP`.  Symlinks further up in the path are still followed, as
  is a destination that ends in a slash.
  
  In releases prior to v2.0 the opt argument was called `symlink`.
  The APIs are 100% compatible if the value `1` was used to enable
  the symlink option.

- `copyfilecb(src, dst, len, opt, cb, arg)`

  Like `copyfile()`, but calls `cb(done, total, arg)` after every block
  written, e.g., to show a progress bar.  If the callback returns
  non-zero the copy is cancelled and the function fails with
  `ECANCELED`.  What was written to `dst` is left for the caller.

- `dirlen(path)`

  Length of the directory part of `path`, what precedes the last slash.
  Zero if there is no slash.  Use with `"%.*s"` or `strlcpy()` to get
  the directory, without modifying `path`, or see `dirnm()`.

  For a file in the root directory, e.g., `/fstab`, the directory part
  is the slash itself and the result is 1.  The root directory has no
  directory part, so a loop that walks up a path ends after the root.

  > **Note:** in Infix a `NULL` path crashed, here the result is 0.  The
  > result for a file in the root directory was 0 in Infix, the same as
  > for a file name without a directory.

- `dirnm(buf, len, path)`

  Like `dirname()`, but never modifies its argument.  Copies the
  directory part of `path` to `buf`, and returns `buf`.  A `path`
  without a slash gives `.`, and the root directory gives `/`.  Like
  `basenm()` it does not skip a trailing slash.  Returns `NULL` if the
  directory does not fit in `buf`, which is then the empty string.

- `dir(dir, ext, filter, list, strip)`

  Wrapper for `scandir()` with optional filter.  Returns a list of
  names: files and directories that must be freed after use.  See
  the unit test for an example, or take a look at `glob(3)`, it's
  probably what you want anyway.

- `fcopyfile(src, dst)`

  Like `copyfile()` but uses already open `FILE *` pointers.  Copies
  from current file positions to current file positions until EOF.

- `fdperm(fd, mode, uid, gid)`, `dirperm(path, mode, uid, gid)`

  Set mode and owner of an open file, or of a directory.  Use mode 0 to
  keep the mode, and -1 to keep the owner or the group.  Only what
  differs is changed, so a file that already is as requested is never
  touched.  `dirperm()` does not follow a symlink at `path`.

  > **Note:** unlike in Finit, the mode is set again after a change of
  > owner or group, which may clear the set-user-ID and set-group-ID
  > bits.  `dirperm()` opens the directory, so it fails with `EACCES`
  > on a directory the caller cannot read, same as in Finit.

- `fexist(file)`

  Check for the existence of a file, returns True(1) or False(0).

- `fisdir(path)`

  Check for the existence of a directory, returns True(1) or False(0).

- `fismnt(dir)`, `ismnt(file, dir, opt)`

  Check if `dir` is a mount point.  `fismnt()` looks in `/proc/mounts`,
  `ismnt()` in any `file` in `fstab` format, and can also check that the
  entry has a mount option, e.g., `"rw"`.

  > **Note:** in Finit the first entry for `dir` was used, now it is the
  > last one, which in `/proc/mounts` is the mount in effect.  Options
  > are matched with `hasmntopt()`, so `"errors"` matches the option
  > `errors=remount-ro`.  The arguments are `const`.

- `fopenf(mode, fmt, ...)` and `vfopenf(mode, fmt, ap)`

  Like `fopen()`, but takes a formatted string as argument.  This
  greatly simplifies operations that usually consist of composing a
  filename from parts into a dynamic buffer before actually opening
  the file.
  
  > **Notice:** the swapped order of `pathname` and `mode`!

- `fopenp(path, mode, group)`, `fopenfp(mode, group, fmt, ...)`

  Open a file for writing, like `fopen()` with mode `"w"`, and give it
  the `mode` and `group` asked for, whatever the umask.  For a daemon
  with a restrictive umask that writes a file someone else must read.
  The `group` may be `NULL`.  Fails without touching the file if the
  group does not exist.  If the mode or group cannot be set, the file is
  left empty.

  > **Note:** in Infix an unknown group was logged and the file created
  > anyway, owned by group root.  A failure to set the mode or group
  > was also only logged.  Both are now errors, `NULL` is returned and
  > nothing is logged.  The owner was forced to root, now it is left
  > alone, and so is the group when `group` is `NULL`.

- `fremove(fmt, ...)`

  Like `remove()`, but takes a formatted string as argument.  This
  greatly simplifies operations that usually consist of composing a
  filename from parts into a dynamic buffer before actually removing
  the file.

- `fsendfile(src, dst, len)`

  Copy data between file streams, very similar to `fcopyfile()`, but
  `dst` is allowed to be `NULL` to be able to read and discard `len`
  bytes from `src`.

- `fslurp(lenp, fmt, ...)` and `vfslurp(lenp, fmt, ap)`

  Read a whole file, with the name given as a formatted string, into a
  malloc'ed buffer that the caller must free.  The buffer is always NUL
  terminated, and the number of bytes read is returned in `lenp`, if it
  is not `NULL`.  Works also for files in `/proc` and `/sys`, which
  report their size as zero.

- `is_dir_empty(path)`

  Check if `path` is a directory with nothing in it.  Returns 0 also
  when `path` is not a directory, or cannot be read.

- `lfopen(file, sep)`, `lfclose(lf)`

  LITE file API for parsing UNIX style configuration files like
  `/etc/protocols` and `/etc/services`.

- `lftok(lf)`

  Read tokens, delimited by `sep`, from file opened with `lfopen()`.

- `lfgetkey(lf, key)`

  Find `key` in file opened with `lfopen()`, return value/argument.

- `lfgetint(lf, key)`

  Wrapper for `lfgetkey()`, returns positive integer value to `key`,
  or `-1` if `key` is not found.

- `fgetint(file, sep, key)`

  Wrapper for `lfopen()`, `lfgetint()`, and `lfclose()`.  Useful for
  when only reading a single `key` from a file.

- `fgetkey(file, key)`

  Find the value of `key` in a file with `key=value` lines, like
  `/etc/os-release`.  A quoted value is unquoted.  The result is in a
  buffer owned by the function that the next call overwrites, so copy
  it if you need it for longer.  Returns `NULL` if `key` is not found.

  > **Note:** in Infix a line was limited to 255 characters, here there
  > is no limit.  The next call may free the buffer, not only overwrite
  > it, so a pointer from an earlier call must not be used after it.

- `fgetval(line, key, sep)`

  If `line` starts with `key`, followed by any of the characters in
  `sep`, return the value in a malloc'ed string.  A quoted value is
  unquoted.  Use `sep` "= \t" to also accept `key = value`.

  > **Note:** in Finit a key with a character from `sep` in it never
  > matched, now it can.  A value of only one quote character came back
  > empty, now it is returned as is.

- `makepath(dir)`

  Create all components of the specified directory, with mode 0777 less
  the process umask.

- `mkpath(dir, mode)`

  Like `makepath()`, but also takes a `mode_t` permission mode argument.
  Directories get exactly `mode`, the umask is not applied.

- `fmkpath(mode, fmt, ...)`

  Like `mkpath()`, but takes a formatted string as argument.

  > **Notice:** the swapped order of `pathname` and `mode`!

- `mkparent(path, mode)`

  Create the directory a file is to be created in, like `mkpath()` for
  what precedes the last slash in `path`.  A `path` without a directory
  part is not an error.

  > **Note:** in Finit this returned nothing, now it returns what
  > `mkpath()` does.  Finit used `dirname()`, so for a `path` ending
  > with a slash, `/a/b/`, it created `/a`.  Now `/a/b` is created.
  >
  > In Infix it took only the path and worked out the mode from its own
  > table of locations, with search permission added.  Do that before
  > the call and pass the mode here.

- `movefile(src, dst)`

  Like `copyfile()`, but renames `src` to `dst`, or recreates symlink
  with the `dst` name.  On successful operation the source is removed
  and the function returns POSIX OK (0).

  To another file system the file is copied, with the modification
  time of the original, and its owner and group when that is allowed.
  Only then does the copy get any set-user-ID and set-group-ID bits,
  like `mv(1)`.  What is at the destination is replaced, as with a
  rename, also if it is a symlink, and not until the copy is complete.
  If the move fails, both source and destination are as they were.  A
  directory can only be moved within a file system.

- `paste(buf, len, dir, file)`

  Join a directory and a file name with exactly one slash between them,
  whether or not `dir` ends with a slash or `file` starts with one.
  Returns the length of the full path, like `snprintf()`.

  > **Note:** in Finit a `dir` ending with a slash and a `file` starting
  > with one gave two slashes.  Now it is one, and the length returned
  > is one less.

- `readn(fd, buf, len)`, `writen(fd, buf, len)`

  Read or write exactly `len` bytes.  Plain `read()` and `write()` may
  transfer less on a pipe or socket, and fail with `EINTR` when a signal
  arrives.  These keep going until done.  `readn()` returns less than
  `len` only at end of file.

  > **Note:** these replace `__io_read_full()` and `__io_write_all()`
  > in Finit, and `yangerd_read_all()` and `yangerd_write_all()` in
  > Infix.  Those returned 0 on success, and -1 at end of file, in
  > Infix with `errno` set to `ECONNRESET`.  These return the number of
  > bytes, so compare the result with `len`.  End of file is a short
  > count with `errno` unchanged, not an error.

- `rmrf(path)`, `rmcontents(path)`

  Remove a file or directory recursively, like `rm -rf`.  Symlinks are
  removed, never followed, and a missing `path` is not an error.
  `rmcontents()` empties a directory but keeps the directory itself.

  If something cannot be removed, e.g., a mount point, the rest is still
  removed and the first error is returned.

  > **Note:** in Finit and Infix these always returned 0 and logged any
  > failure, except `EBUSY` which was ignored.  Now nothing is logged
  > and any failure, also `EBUSY`, gives -1 with `errno` set.  A `NULL`
  > path is an error, `EINVAL`.
  >
  > `rmrf()` did nothing unless `path` was a directory, or a symlink to
  > one, now it also removes a file and any symlink.  `rmcontents()` did
  > nothing for a file or a symlink to a directory, now that is an
  > error.

- `rsync(src, dst, opt, *filter())`

  Very simple `rsync()` to copy files and directories recursively.  It
  supports pruning files from the destination tree that do not exist in
  the source tree and preserving the mtime of the source files.  The opt
  argument can be a mask of:
  
  - `LITE_FOPT_RSYNC_DELETE (0x01)`
  - `LITE_FOPT_KEEP_MTIME   (0x02)`
  - `LITE_FOPT_RSYNC_LINKS  (0x04)`
  - `LITE_FOPT_NOSUID       (0x08)`, for the files, see `copyfile()`
  - `LITE_FOPT_RSYNC_DIRLINKS (0x20)`
  
  Symlinks in the source tree are followed by default, the destination
  gets a copy of what they point to.  With `LITE_FOPT_RSYNC_LINKS` a
  symlink to a file, or a dangling symlink, is recreated in the
  destination instead.  Symlinks to directories are still followed,
  add `LITE_FOPT_RSYNC_DIRLINKS` to have them recreated as well.

  With `LITE_FOPT_RSYNC_LINKS` a symlink in the destination is never
  followed.  If one sits where a file or directory from the source
  goes, it is removed first.
  
  When the source is a directory the destination is one too.  It is
  created if it does not exist, with or without a slash at the end.
  Before v2.7 it had to exist, or end in a slash, or every file was
  copied to the same name: that of the destination.

  In releases prior to v2.0 the argument controlling pruning was called
  `delete`, it is now called `opt`.  The APIs are 100% compatible if the
  value `1` was used.

- `tempfile()`

  Secure replacement for `tmpfile()`.  Creates an invisible temporary
  file in `/tmp` that is removed when the returned `FILE` pointer is
  closed.
  
  **Note:** Requires Linux v3.11, or later, will fall back to the old
    and unsafe `tmpfile()` on older systems.

- `truncatef(length, fmt, ...)`

  Like `truncate()`, but takes a formatted string as argument.  This
  simplifies some operations when the filename otherwise have to be
  composed from parts into a separate array before calling the real
  function.

- `which(cmd)`, `whichp(cmd)`

  C implementation of UNIX which(1).  Returns a malloc'ed string with the
  full path to `cmd` on success, otherwise `NULL`.
  
  `whichp()` is a predicate function, returns `TRUE` or `FALSE`.

  **Note:** `which("/bin/ps aux")` will return `/bin/ps`, or `TRUE`,
  provided of course `/bin/ps` exists.

- `fparseln(fp, *len, *lineno, delim, flags)`

  From *BSD, missing on Linux.
  http://man.openbsd.org/OpenBSD-current/man3/fparseln.3


Reading and Writing Values
--------------------------

These functions can be used to simplify access to data in `/proc` and
`/sys` on a Linux system.

### String Functions

- `readsnf(line, len, fmt, ...)`

  Read first line from a file composed from `fmt`, with optional args.
  At most `len` bytes from the file are stored in `line`.

  On success this function returns `line` with any trailing newlines
  `chomp()`ed off.  On error `NULL` is returned.

- `vreadsnf(line, len, fmt, ap)`

  Similar to `readsnf()` but takes a `va_list` argument instead.

- `writesf(str, mode, fmt, ...)`

  Write the string buffer `str`, with an additional newline, to a file
  composed from `fmt`, with optional args.  The file is opened with the
  given `mode`, e.g. "w+", which allows for both replacing and appending
  file content.

  The function returns POSIX OK(0) on success or -1 on failure with the
  `errno` variable set to a value from either `fopen()` or `fclose()`.

### Integer Functions

Read and write 32-bit and 64-bit signed values from/to files.

- `vreadllf(value, fmt, ap)` and `readllf(value, fmt, ...)`

  Only the first line is read.  If the line has newline that is stripped
  before calling `strtoll()` on the line.  The arguments to the latter
  function is such that it can convert also from a hexadecimal value.

  This function may fail and return -1 on opening the file, reading a
  line, or if the `strtoll()` function fails.  All of which set the
  `errno` variable.  Otherwise this function return POSIX OK(0).

- `readdf(value, fmt, ...)`

  Read a signed 32-bit value from a file composed from `fmt`, with
  optional args.  This function use `vreadllf()` with an additional
  range checking for `INT_MIN` and `INT_MAX`.  Values outside that
  cause this function to return -1 with `errno` set to `ERANGE`.

- `writedf(value, mode, fmt, ...)`

  Write a signed 32-bit `value` to a file composed from `fmt`, with
  optional args.  The file is opened with the given `mode`, e.g. "w+",
  which allows for both replacing and appending file content.

  The function returns POSIX OK(0) on success or -1 on failure with the
  `errno` variable set to a value from either `fopen()` or `fclose()`.

- `writellf(value, mode, fmt, ...)`

  Write a signed 64-bit `value` to a file composed from `fmt`, with
  optional args.  The file is opened with the given `mode`, e.g. "w+",
  which allows for both replacing and appending file content.

  The function returns POSIX OK(0) on success or -1 on failure with the
  `errno` variable set to a value from either `fopen()` or `fclose()`.


Strings
-------

Trim, match, convert, and safely copy strings.

- `atonum(str)`

  Convert string to natural number, works for 32-bit non-negative
  integers.  Returns -1 on error.  (Uses `strtonum()` internally.)

- `min(a,b)`/`max(a,b)`

  These macros take care to avoid double evaluation.

- `chomp(str)`

  Perl like chomp function, chop off last char if newline.

- `strmatch(str, list)`, `strnmatch(str, list, len)`

  Find matching string in an array of strings.  Returns index in array on
  match, or `-1` on error or not found.  `strnmatch()` takes an extra arg
  to compare only `len` number of characters from `str`.

- `fputq(str, fp)`, `fputsq(str, fp)`, `fputqw(str, fp)`

  Write a string in quotes.  `fputq()` uses double quotes and escapes
  double quotes and backslashes, for configuration files where the
  reader unescapes quoted values.  `fputsq()` uses single quotes, so a
  shell reading the output sees one word and expands nothing in it.
  `fputqw()` does the same for each word in `str`, with a space before
  every word, for a list of arguments.

  > **Note:** in Infix `fputsq()` and `fputqw()` returned nothing.  All
  > three now return 0, or `EOF` on error.

- `istrue(arg, defval)`

  Interpret a string as a boolean: `true`, `on`, and `1` give 1, and
  `false`, `off`, and `0` give 0.  Anything else, also `NULL`, gives
  `defval`.  Case sensitive.

- `memsz(sz, buf, len)`

  Format a size in bytes for people to read, with one decimal and a
  unit, k, M, G, or T, in multiples of 1024.  E.g., 1536 is `1.5k`.
  Returns `buf`.

  > **Note:** in Finit a size of zero gave `--.--`, now it gives `0.0k`.
  > The decimal was the remainder divided by 102, which could come out
  > as two digits, `1.10G` for just below 2 GiB.  It is now a true
  > tenth, rounded down, so that is `1.9G`, and other sizes may differ
  > by one in the decimal.  Sizes from 1024 GiB are given in T, they
  > used to be given in G.

- `strtobytes(arg)`

  Parse a size in bytes with an optional unit: k, M, G, or T for
  multiples of 1000, and Ki, Mi, Gi, or Ti for multiples of 1024.
  Returns -1 with `errno` set if `arg` is not a size, or is too large.

  > **Note:** in Finit this returned `int`, so anything from 3G and up
  > overflowed, now it returns `long long`.  The argument is `const`
  > and no longer modified.  New are the T unit, the units for
  > multiples of 1024, and `errno` on error.  Text after the unit, as
  > in `1MB`, was ignored and now is an error.  So are the empty string
  > and a unit without a number, which gave 0.

- `strtrim(str)`

  Trims a string from any leading and trailing white-space, returns the
  trimmed result in the same buffer.

- `unquote(str)`

  Strip matching single or double quotes from a string, in place.
  Returns a pointer to the unquoted string.

  > **Note:** this is the Infix function.  A string that is only one
  > quote character came back empty, now it is returned as is.  `NULL`
  > crashed, now it is returned as is too.  Finit has another function
  > with this name, `unquote(char **str, char *end)`, which this one
  > does not replace.

- `strdupa(str)`

  From GNU, does not exist on *BSD and some other platforms.
  http://man7.org/linux/man-pages/man3/strdupa.3.html

- `strndupa(str)`

  From GNU, does not exist on *BSD and some other platforms.
  http://man7.org/linux/man-pages/man3/strndupa.3.html

- `strnlen(str, lim)`

  From GNU, does not exist on *BSD and some other platforms.
  http://man7.org/linux/man-pages/man3/strnlen.3.html

- `strlcpy(dst, src, len)`

  From *BSD.  Most C libraries have it these days, GLIBC since v2.38.
  It is only in libite when the C library does not have it.
  http://www.openbsd.org/cgi-bin/man.cgi/OpenBSD-current/man3/strlcpy.3

- `strlcat(dst, src, len)`

  From *BSD.  Most C libraries have it these days, GLIBC since v2.38.
  It is only in libite when the C library does not have it.
  http://www.openbsd.org/cgi-bin/man.cgi/OpenBSD-current/man3/strlcat.3

- `strtonum()`

  From *BSD, missing in GLIBC.  Like the two above it is only in libite
  when the C library does not have it.
  http://www.openbsd.org/cgi-bin/man.cgi/OpenBSD-current/man3/strtonum.3

  Which of these a build of libite has is in `<libite/liteconf.h>`,
  e.g., `LITE_PROVIDES_STRLCPY` is 1 when `strlcpy()` is in libite and
  0 when it comes from the C library.  `lite.h` and `strlite.h` declare
  the ones in libite and include `string.h` and `stdlib.h` for the rest,
  so there is nothing to change in a program that uses them.


Processes
---------

PID files and running other programs.

- `getuser(username, home)`, `getgroup(group)`

  Look up the UID of a user, or the GID of a group.  A `NULL` or empty
  name is the superuser, or its group.  Returns -1 if the name does not
  exist.  If `home` is not `NULL` it is set to the home directory of
  the user, in static storage that the next call overwrites.

  > **Note:** Finit built with `--enable-static` read `/etc/passwd` and
  > `/etc/group` directly instead of calling the C library, and set
  > `home` to `/`.  That variant is not here.  Infix has a static
  > `getuser(void)` in `bin/copy.c`, which must be renamed or it will
  > not compile with this prototype in `lite.h`.

- `pid_alive(pid)`, `pid_getnm(pid, name, len)`

  Check if a process is running, and get its name, from `/proc`.  With
  `name` set to `NULL` the name is returned in a static buffer.

  > **Note:** in Finit the name came from the first line of
  > `/proc/PID/status`, where the kernel escapes some characters, e.g.,
  > a newline.  It is now read as is from `/proc/PID/comm`.

- `pidfile(name)`

  Create a daemon PID file using either the `name` as a full path, if
  `name` starts with `/`, or in `_PATH_VARRUN` using `name` as the
  basename of the application.  If `name` is `NULL`, then `__progname`
  is used as the basename.  The resulting file name is available to the
  user as a read-only pointer:

        extern char *__pidfile_name;

  Use this function to create a PID file for your daemon when it is
  ready to receive signals.  A client application may poll for the
  existence of this file, so make sure to have your signal handlers
  properly setup before calling this function.

  The PID file is removed when the program exits, using an `atexit()`
  handler.  However, depending on how the program terminates the file
  may still exist even though the program is no longer running.

  Calling this function multiple times updates the mtime of the file.
  Only one `atexit()` handler is created, regardless of the amount of
  times the function is called.  If the file is removed, subsequent
  calls to this function will recreate the file.
  
  From *BSD, missing on Linux.
  http://www.openbsd.org/cgi-bin/man.cgi/OpenBSD-current/man3/pidfile.3

  **Note:** the version of `pidfile()` in -lite has been extended to
  handle it being called multiple times, i.e. to not create multiple
  `atexit()` handlers, and also to export a few internal paths:

	- `__pidfile_path`: prefix path, default `_PATH_VARRUN`.  Notice the
	  trailing slash requirement if you want to override it!
	- `__pidfile_name`: full path to PID file , similar to `__progname`.
	  See above for details.

- `pidfile_read(pidfile)`

  Read PID from pid file created by `pidfile()`.

- `pidfile_signal(pidfile, signal)`

  Send signal to PID found in pid file created by `pidfile()`.

- `runbg(cmd, delay)`

  Run a command in the background, after delay microseconds, essentially
  a background `execvp()` with a delay.  The function employs double-fork
  to prevent zombies and closes all open files, including stdio.

  Not available on systems without `fork()`, e.g., uClibc on a CPU with
  no MMU.  The library is then built without it.

```C
    char *cmd[] = { "sh", "-c", "echo 'hej' >/tmp/foo", NULL};

    runbg(cmd, 200000); /* Create /tmp/foo after 200 millisec */
    /* Execution continues here immediately */
```

- `systemf(fmt, ...)`

  Like `system()`, but takes a formatted string as argument.  This
  greatly simplifies operations that usually consist of composing a
  command from parts into a dynamic buffer before calling it.

- `systemv(args)`, `systemv_silent(args)`, `fsystemv(args, in, out, err)`

  Like `system()`, but without a shell.  The command and its arguments
  are given as a `NULL` terminated array and handed to `execvp()` as
  they are, so there is nothing to quote and no shell injection.

  `systemv_silent()` discards the output of the command.  `fsystemv()`
  takes a `FILE` pointer each for stdin, stdout, and stderr of the
  command, where `NULL` means inherit from the caller.

  Returns the exit code of the command, or 127 if it could not be run.
  Not available on systems without `fork()`, see `runbg()`.

  > **Note:** in Infix the result was 255 when the command could not be
  > run, now it is 127, like the shell.  An empty `args` is an error,
  > `EINVAL`, and a signal to the caller no longer ends the wait for
  > the command.


Terminal
--------

Keys, screen size, progress bars, and yes-or-no prompts.

- `getkey()`

  Read a key from the terminal.  The escape sequences for arrow keys,
  function keys and so on are returned as one key: `K_UP`, `K_DOWN`,
  `K_LEFT`, `K_RIGHT`, `K_HOME`, `K_END`, `K_PGUP`, `K_PGDN`, `K_INS`,
  `K_DEL`, and `K_F1` to `K_F12`, from `conio.h`.  Other keys are the
  byte they send.  Returns `K_UNKNOWN` for a sequence it does not know,
  `K_INTR` when a signal arrives instead of a key, e.g., `SIGWINCH`, and
  `EOF` at end of file.

  The terminal should be in raw mode, see `ttraw()`.

- `initscr(row, col)`

  Get the size of the terminal.  Asks the kernel first, and falls back
  to probing the terminal with escape sequences, or 24x80 when stdio is
  not a terminal.

- `progress(percent, max_width)`

  Simple ASCII progress bar with a spinner.  Start it with `percent=0`
  and set the `max_width=chars` to indicate width of the progress bar.
  Called multiple times with the same percentage value cause spinner to
  spin.

- `rawgetch()`

  Read one key from the terminal, without waiting for enter and without
  echo.  Returns the key, or `EOF`.  When stdin is not a terminal it is
  the same as `getchar()`.

  > **Note:** this replaces the two copies in Infix.  Like the one in
  > `factory`, it returns `int`, with `EOF` on error and end of file.
  > The one in `bin` returned `char`, with -1 for both.  Both failed
  > when stdin was not a terminal, this one reads from it anyway.

- `ttraw()`, `ttcooked()`

  Set the terminal in raw mode, where every key is available as it is
  pressed, without echo, and Ctrl-C is a key like any other.  Use with
  `getkey()` for a full screen program.  `ttcooked()` restores the mode
  the terminal had.

  > **Note:** like in Finit these return 0 or non-zero, but nothing is
  > printed on error.  Raw mode here also turns off signals from the
  > keyboard, `ISIG`, which Finit left on.

- `yorn(fmt, ...)`

  Pose a question to user, appended with `(y/N)?`, returns `TRUE` for
  yes (both `y` and `Y` are handled) and `FALSE` for everything else.


Networking
----------

Interface setup and a small telnet client.

- `ifconfig(ifname, addr, mask, up)`

  Basic ifconfig like operations on an interface.  Only supports IPv4
  addresses.  Note that mask is not CIDR notation.

- `telnet_open(addr, port), telnet_close(ctx), telnet_expect(ctx, script, output)`

  Poor mans telnet expect in C.  Opens connection to a Telnet service;
  FTP, Telnet, similar, and run an expect-like script.

- `telnet_session(addr, port, script output)`

  Wrapper for the above three in one API.


Macros and Memory
-----------------

Bit and array helper macros, `reallocarray()`, and the *BSD queue and
tree macros.

- `ISCLR(word,bit)`

  Is bit in (integer) word cleared?

- `ISSET(word,bit)`

  Is bit in (integer) word set?

- `ISOTHER(word,bit)`

  Are any other bits, except bit, in (integer) word set?

- `SETBIT(word,bit)`

  Set bit in (integer) word.

- `CLRBIT(word,bit)`

  Clear bit in (integer) word.

- `NELEMS(array)`

  Returns the number of elements in an array.  From the great book, The
  Practice of Programming, by Kernighan and Pike.

- `reallocarray(ptr, nmemb, size)`

  From *BSD, in GLIBC since v2.26.  Only in libite when the C library
  does not have it, see `strtonum()` for details.
  http://man.openbsd.org/OpenBSD-current/man3/reallocarray.3

- `sys/queue.h` API

  From *BSD, with the `_SAFE` macros that GLIBC lacks.
  http://www.openbsd.org/cgi-bin/man.cgi/OpenBSD-current/man3/LIST_EMPTY.3

- `sys/tree.h` API

  From *BSD, missing on Linux.
  Niels Provos' famous splay and red-black tree implementation.

  http://www.openbsd.org/cgi-bin/man.cgi/OpenBSD-current/man3/SPLAY_FOREACH.3
