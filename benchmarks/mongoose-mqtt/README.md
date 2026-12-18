To build the ./harness binary: make harness
To build the patch: make patch

Results in a stack buffer overflow ASan report
./harness poc.bin

The Shiva patched version. You will see "SUBSCRIBE too large" message and a clean exit
SHIVA_MODULE_PATH=./patch.o shiva ./harness poc.bin

