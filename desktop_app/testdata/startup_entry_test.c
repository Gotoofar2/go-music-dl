#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
extern int MusicDLEntry(int argc, char **argv);
#ifndef __APPLE__
extern char **environ;
char ***_NSGetEnviron(void) { return &environ; }
#endif
static char **original;
static int guest;
int musicDLMockGoMain(int argc, char **argv) {
    assert(argc == 1 && !strcmp(argv[0], "/guest/MusicDL"));
    if (!guest) {
        assert(argv == original);
        return 77;
    }
    assert(argv != original && !argv[1]);
    size_t i = 2;
    int foundHome = 0;
    for (; argv[i]; i++) {
        if (!strncmp(argv[i], "HOME=", 5)) {
            assert(!strcmp(argv[i] + 5, getenv("HOME")));
            foundHome = 1;
        }
    }
    assert(foundHome && !strcmp(argv[i+1], "/guest/MusicDL") && !argv[i+2]);
    return 78;
}
int main(void) {
    char *argv[] = {"/guest/MusicDL", NULL, "HOME=/stale-host", NULL, "/host/LiveContainer", NULL};
    original = argv;
    unsetenv("LC_HOME_PATH");
    assert(MusicDLEntry(1, argv) == 77);
    char tmp[] = "/tmp/musicdl-entry-test-XXXXXX";
    assert(mkdtemp(tmp));
    char path[256];
    snprintf(path,sizeof(path), "%s/Documents", tmp);
    assert(mkdir(path,0700)==0);
    setenv("HOME",tmp,1);
    setenv("LC_HOME_PATH","/host/Data",1);
    guest = 1;
    assert(MusicDLEntry(1, argv)==78);
    snprintf(path,sizeof(path), "%s/Documents/musicdl-startup.log", tmp);
    FILE *f=fopen(path,"r");assert(f);
    char data[256]={0};fread(data,1,sizeof(data)-1,f);fclose(f);
    assert(strstr(data,"native-vector-ready"));
    assert(!strstr(data,tmp));
    puts("mock native wrapper standalone and guest branches passed");
    unlink(path);
    snprintf(path,sizeof(path), "%s/Documents", tmp);
    rmdir(path);rmdir(tmp);
}
