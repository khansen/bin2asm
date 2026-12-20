INSTALL = install
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Wconversion -g
PYTHON ?= python3
LFLAGS =
OBJS = bin2asm.o

prefix = /usr/local
datarootdir = $(prefix)/share
datadir = $(datarootdir)
exec_prefix = $(prefix)
bindir = $(exec_prefix)/bin
infodir = $(datarootdir)/info
mandir = $(datarootdir)/man
docbookxsldir = /sw/share/xml/xsl/docbook-xsl

bin2asm: $(OBJS)
	$(CC) $(LFLAGS) $(OBJS) -o bin2asm

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: bin2asm
	$(PYTHON) tests/test_bin2asm.py

install: bin2asm
	$(INSTALL) -m 0755 bin2asm $(bindir)

.PHONY: test clean

clean:
	rm -f *.o bin2asm bin2asm.exe
