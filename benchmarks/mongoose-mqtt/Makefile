all: harness patch
harness:
	clang -fsanitize=fuzzer,address -g -O0 -I. harness.c mongoose.c -o harness
patch:
	gcc -mcmodel=large -fno-stack-protector -I/opt/shiva/include -I. -c patch.c
	gcc -mcmodel=large -fno-stack-protector -I/opt/shiva/include -I. -c splice_patch.c
	gcc -mcmodel=large -fno-stack-protector -I/opt/shiva/include -I. -c dwarf_patch.c
clean:
	rm -f harness *.o
