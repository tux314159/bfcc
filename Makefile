GADGETS = gadgets/init.bin gadgets/ptr_next.bin gadgets/ptr_prev.bin gadgets/ptr_incr.bin gadgets/ptr_decr.bin gadgets/input.bin gadgets/output.bin gadgets/jz.bin gadgets/jnz.bin gadgets/exit.bin
TESTS = tests/factor.bin

all: bfcc $(TESTS)


bfcc: bfcc.c $(GADGETS)
	$(CC) -o $@ $<

gadgets/%.bin: gadgets/%.S
	$(CC) -c -o $(@:.bin=.o) $<
	objcopy -O binary -j.text $(@:.bin=.o) $@
	rm $(@:.bin=.o)

tests/%.bin: tests/%.b bfcc
	./bfcc $< $@
	chmod +x $@
