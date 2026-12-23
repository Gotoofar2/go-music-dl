//go:build ios && cgo

package main

/*
#cgo CFLAGS: -x objective-c
#cgo LDFLAGS: -framework Foundation
#import <Foundation/Foundation.h>
#include <stdlib.h>
#include <string.h>

static char *musicDLCopyHome(void) {
	const char *home = getenv("HOME");
	if (home && *home) {
		return strdup(home);
	}
	@autoreleasepool {
		NSString *directory = NSHomeDirectory();
		const char *path = directory.fileSystemRepresentation;
		return path && *path ? strdup(path) : NULL;
	}
}
*/
import "C"

import (
	"log"
	"os"
	"unsafe"
)

func init() {
	// LiveContainer may provide HOME to libc but omit it from Go's environment.
	if os.Getenv("HOME") != "" {
		return
	}
	home := C.musicDLCopyHome()
	if home == nil {
		log.Print("MusicDL: no home directory from libc or Foundation")
		return
	}
	defer C.free(unsafe.Pointer(home))
	if err := os.Setenv("HOME", C.GoString(home)); err != nil {
		log.Printf("MusicDL: cannot set HOME: %v", err)
	}
}
