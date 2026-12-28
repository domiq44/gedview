#ifndef GEDVIEW_PLATFORM_H
#define GEDVIEW_PLATFORM_H

#ifdef _WIN32
#include <stdio.h>
#include <sys/types.h>
#include <windows.h>
#include <shellapi.h>
#include <direct.h>
#include <io.h>
#define GEDVIEW_PATH_MAX MAX_PATH
#define GEDVIEW_GET_HOME() getenv("USERPROFILE")
#define GEDVIEW_PATH_SEP '\\'
#define GEDVIEW_MKDIR(path) mkdir(path)
#define GEDVIEW_REALPATH(path, resolved) _fullpath(resolved, path, GEDVIEW_PATH_MAX)
ssize_t gedview_getline(char **lineptr, size_t *n, FILE *stream);
#define GEDVIEW_GETLINE(line, cap, file) gedview_getline(line, cap, file)
#define GEDVIEW_READLINK(path, buf, size) -1
#define GEDVIEW_SETENV(name, value) _putenv_s(name, value)
#define GEDVIEW_UNSETENV(name) _putenv_s(name, "")
#else
#include <limits.h>
#include <unistd.h>
#define GEDVIEW_PATH_MAX PATH_MAX
#define GEDVIEW_GET_HOME() getenv("HOME")
#define GEDVIEW_PATH_SEP '/'
#define GEDVIEW_MKDIR(path) mkdir(path, 0700)
#define GEDVIEW_REALPATH(path, resolved) realpath(path, resolved)
#define GEDVIEW_GETLINE(line, cap, file) getline(line, cap, file)
#define GEDVIEW_READLINK(path, buf, size) readlink(path, buf, size)
#define GEDVIEW_SETENV(name, value) setenv(name, value, 1)
#define GEDVIEW_UNSETENV(name) unsetenv(name)
#endif

#endif /* GEDVIEW_PLATFORM_H */
