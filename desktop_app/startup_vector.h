#ifndef MUSICDL_STARTUP_VECTOR_H
#define MUSICDL_STARTUP_VECTOR_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// The Go Darwin executable startup expects [argv, NULL, envp, NULL,
// executable path, NULL]. LiveContainer calls the guest's entry point as
// an ordinary C function after replacing HOME in libc, so the original
// argv-adjacent envp can be stale. Supply a stable vector from live libc.
static void musicDLFreeVector(char **v, size_t slots) {
    if (!v) return;
    for (size_t i = 0; i < slots; ++i) free(v[i]);
    free(v);
}

static char **musicDLMakeVector(int argc, char **argv, char **envp, size_t *slots) {
    *slots = 0;
    if (argc <= 0 || argc > 65536 || !argv || !argv[0] || !envp) return NULL;
    size_t envc = 0;
    while (envc < 65536 && envp[envc]) ++envc;
    if (envc == 65536) return NULL;
    size_t n = (size_t)argc + envc + 4;
    char **v = calloc(n, sizeof(char *));
    if (!v) return NULL;
    for (int i = 0; i < argc; ++i) {
        if (!argv[i] || !(v[i] = strdup(argv[i]))) goto failed;
    }
    for (size_t i = 0; i < envc; ++i) {
        if (!(v[(size_t)argc + 1 + i] = strdup(envp[i]))) goto failed;
    }
    // Darwin's Go runtime sysargs reads the first Apple vector entry.
    // Use the guest executable path passed by LiveContainer as argv[0].
    v[(size_t)argc + 2 + envc] = strdup(argv[0]);
    if (!v[(size_t)argc + 2 + envc]) goto failed;
    *slots = n;
    return v;
failed:
    musicDLFreeVector(v, n);
    return NULL;
}

#endif
