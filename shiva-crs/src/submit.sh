#!/bin/bash

set -e
mkdir -p /opt/shiva-crs/build-output

# The fuzz project is mounted at $OSS_CRS_FUZZ_PROJ
# Or you can copy it with libCRS download-source fuzz-proj

cd "$OSS_CRS_FUZZ_PROJ"
make harness
cp harness /opt/shiva-crs/build-output/harness

# Submit it under the name "build" that run.c later downloads
libCRS submit-build-output /opt/shiva-crs/build-output build
echo "libCRS submit-build-output succeeded. Check /opt/shiva-crs/build-output."
