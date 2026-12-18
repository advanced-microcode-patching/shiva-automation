#!/bin/bash -eu

# OSS-Fuzz sets $CC, $CFLAGS, $OUT, etc.
$CC $CFLAGS -I. \
    harness.c mongoose.c \
    -o $OUT/harness \
    $LIB_FUZZING_ENGINE
