#!/bin/sh
# Copy this to ~/git/oss-crs and run it ./test_shiva.sh
#
# Rebuild the CRS images with your updated run.c
uv run oss-crs prepare \
  --compose-file ~/git/shiva-automation/shiva-crs/compose.yaml

# Re-build the target (if needed)
uv run oss-crs build-target \
  --compose-file ~/git/shiva-automation/shiva-crs/compose.yaml \
  --fuzz-proj-path ~/git/shiva-automation/benchmarks/mongoose-mqtt

# Run again
uv run oss-crs run \
  --compose-file ~/git/shiva-automation/shiva-crs/compose.yaml \
  --fuzz-proj-path ~/git/shiva-automation/benchmarks/mongoose-mqtt \
  --target-harness harness \
  --pov-dir ~/git/shiva-automation/benchmarks/mongoose-mqtt

