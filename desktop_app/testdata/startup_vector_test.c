#include "../startup_vector.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    char path[] = "/guest/MusicDL";
    char home[] = "HOME=/guest/Data";
    char lc[] = "LC_HOME_PATH=/host/Data";
    char *argv[] = {path, "--example", NULL, "HOME=/old/host", NULL};
    char *env[] = {home, lc, NULL};
    size_t n = 0;
    char **v = musicDLMakeVector(2, argv, env, &n);
    assert(v && n == 8);
    assert(strcmp(v[0], path) == 0);
    assert(strcmp(v[1], "--example") == 0 && v[2] == NULL);
    assert(strcmp(v[3], home) == 0 && strcmp(v[4], lc) == 0);
    assert(v[5] == NULL && strcmp(v[6], path) == 0 && v[7] == NULL);
    home[5] = 'X';
    assert(strcmp(v[3], "HOME=/guest/Data") == 0);
    musicDLFreeVector(v, n);
    assert(!musicDLMakeVector(0, argv, env, &n));
    assert(!musicDLMakeVector(2, NULL, env, &n));
    char *empty[] = {NULL};
    v = musicDLMakeVector(2, argv, empty, &n);
    assert(v && n == 6 && !v[3] && strcmp(v[4], path) == 0 && !v[5]);
    musicDLFreeVector(v, n);
    puts("startup vector tests passed");
}
