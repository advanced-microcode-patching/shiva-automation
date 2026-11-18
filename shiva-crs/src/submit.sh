#!/bin/bash

set -e
mkdir -p /opt/shiva-crs/build-output
libCRS submit-build-output /opt/shiva-crs/build-output build
echo "libCRS submit-build-output succeeded. Check /opt/shiva-crs/build-output."

