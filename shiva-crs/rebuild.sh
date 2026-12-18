#!/bin/sh

# Rebuild with no cache so the new run.c is picked up
docker buildx bake -f oss-crs/build.hcl --no-cache --progress=plain
