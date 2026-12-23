//go:build ios && cgo

#include <crt_externs.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "startup_vector.h"

static int musicDLIsGuest(void) {
    const char *host = getenv("LC_HOME_PATH");
    const char *home = getenv("HOME");
    return host && *host && home && *home && strcmp(host, home) != 0;
}

// Trace only fixed stage names, never credentials, paths, environment values
// or request contents. Avoid touching the host's Documents directory.
void MusicDLStartupTrace(const char *stage) {
    if (!musicDLIsGuest()) return;
    const char *home = getenv("HOME");
    char filename[4096];
    int length = snprintf(filename, sizeof(filename),
                          "%s/Documents/musicdl-startup.log", home);
    if (length < 0 || (size_t)length >= sizeof(filename)) return;
    int fd = open(filename, O_WRONLY | O_CREAT | O_APPEND | O_NOFOLLOW, 0600);
    if (fd < 0) return;
    struct stat st;
    if (fstat(fd, &st) == 0 && S_ISREG(st.st_mode) && st.st_size < 65536) {
        dprintf(fd, "%s\n", stage);
        fsync(fd);
    }
    close(fd);
}

__attribute__((constructor))
static void musicDLLoaded(void) {
    MusicDLStartupTrace("--- native-loaded ---");
}

// Go's ordinary executable entry point; the linker selects our wrapper only
// when IOS_LC_COMPAT=1. The standalone path forwards the original vector
// unchanged, just as the ordinary Go executable would receive it.
extern int main(int, char **);
__attribute__((used, visibility("default")))
int MusicDLEntry(int argc, char **argv) {
    if (!musicDLIsGuest()) return main(argc, argv);
    MusicDLStartupTrace("native-entry");
    size_t slots = 0;
    char ***env = _NSGetEnviron();
    char **vector = musicDLMakeVector(argc, argv, env ? *env : NULL, &slots);
    if (!vector) {
        MusicDLStartupTrace("native-vector-failed");
        // Do not proceed with a potentially invalid argv-adjacent vector.
        return 1;
    }
    MusicDLStartupTrace("native-vector-ready");
    int status = main(argc, vector);
    // The ordinary Go startup never returns. Keep the copied strings alive
    // for its entire lifetime; clean up if that invariant ever changes.
    musicDLFreeVector(vector, slots);
    MusicDLStartupTrace("native-go-returned");
    return status;
}
