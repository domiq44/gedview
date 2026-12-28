/* Résout et ouvre les cibles externes autorisées sans interprétation par un shell. */
#ifndef _XOPEN_SOURCE
#define _XOPEN_SOURCE 700
#endif
#include "gedview/ui/external.h"

#include "gedview/ui/platform.h"

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "gedview/ui/external_target.h"

/* Fonction de lancement courant (remplaçable via external_set_launch_fn). */
static external_launch_fn launch_fn = NULL;

#ifdef _WIN32
/* Lance la cible avec l'application associée sous Windows. */
static void default_launch(const char *target) {
    ShellExecuteA(NULL, "open", target, NULL, NULL, SW_SHOWNORMAL);
}
#else
/* Détache xdg-open du terminal tout en récoltant le premier processus enfant. */
static void default_launch(const char *target) {
    pid_t child = fork();
    if (child < 0) return;
    if (child == 0) {
        pid_t opener = fork();
        if (opener < 0) _exit(127);
        if (opener > 0) _exit(0);

        (void)setsid();
        int null_fd = open("/dev/null", O_RDWR);
        if (null_fd >= 0) {
            for (int fd = STDIN_FILENO; fd <= STDERR_FILENO; fd++)
                (void)dup2(null_fd, fd);
            if (null_fd > STDERR_FILENO) close(null_fd);
        }
        execlp("xdg-open", "xdg-open", target, (char *)NULL);
        _exit(127);
    }

    int status;
    while (waitpid(child, &status, 0) < 0 && errno == EINTR) {}
}
#endif

/* Lance la cible par l'intermédiaire de la fonction de lancement courante. */
static void launch(const char *target) {
    if (launch_fn)
        launch_fn(target);
    else
        default_launch(target);
}

/* Remplace la fonction de lancement par fn (NULL rétablit le défaut). */
external_launch_fn external_set_launch_fn(external_launch_fn fn) {
    external_launch_fn previous = launch_fn;
    launch_fn = fn;
    return previous;
}

/* Implémentation par défaut de lancement, exposée pour les tests directs. */
void external_launch_target(const char *target) { default_launch(target); }

/* Filtre les cibles selon leur type puis démarre xdg-open pour les URL ou médias valides. */
void external_open(const char *target, LineLinkKind kind, const char *gedcom_path) {
    char resolved[GEDVIEW_PATH_MAX];
    ExternalTargetType type = external_target_resolve(target, kind, gedcom_path, resolved, sizeof resolved);
    if (type == EXTERNAL_TARGET_URL) {
        launch(target);
        return;
    }
    if (type == EXTERNAL_TARGET_MEDIA) launch(resolved);
}
