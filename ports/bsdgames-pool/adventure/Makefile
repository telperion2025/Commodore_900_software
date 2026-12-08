# Plain make build (macOS cc)
# Build order follows upstream: 'setup' compiles the glorkz database into data.c,
# which is then compiled into the adventure binary.
CC    ?= cc
CFLAGS += -std=c11 -O2

setup: setup.c crc.c
	$(CC) $(CFLAGS) -o $@ setup.c crc.c

data.c: glorkz setup
	./setup glorkz > data.c

adventure: main.c init.c done.c save.c subr.c vocab.c wizard.c io.c data.c crc.c hdr.h
	$(CC) $(CFLAGS) -o $@ main.c init.c done.c save.c subr.c vocab.c wizard.c io.c data.c crc.c

clean:
	rm -f setup adventure data.c

.PHONY: clean
