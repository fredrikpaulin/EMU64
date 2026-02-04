# EMU64 - Headless Commodore 64 Emulator
# Portable Makefile for macOS and Linux

CC ?= cc
CFLAGS = -std=c99 -Wall -Wextra -pedantic -O2
CFLAGS_DEBUG = -std=c99 -Wall -Wextra -pedantic -g -DDEBUG

SRCDIR = src
INCDIR = include
TESTDIR = test
BUILDDIR = build

SRCS = $(wildcard $(SRCDIR)/*.c)
OBJS = $(SRCS:$(SRCDIR)/%.c=$(BUILDDIR)/%.o)

TARGET = $(BUILDDIR)/emu64

.PHONY: all clean debug test

all: $(TARGET)

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

$(TARGET): $(BUILDDIR) $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

$(BUILDDIR)/%.o: $(SRCDIR)/%.c | $(BUILDDIR)
	$(CC) $(CFLAGS) -I$(INCDIR) -c -o $@ $<

debug: CFLAGS = $(CFLAGS_DEBUG)
debug: clean $(TARGET)

clean:
	rm -rf $(BUILDDIR)

test: $(TARGET)
	@echo "Running EMU64 tests..."
	@cd $(TESTDIR) && ./run_tests.sh ../$(TARGET)

# Dependencies
$(BUILDDIR)/main.o: $(SRCDIR)/main.c $(INCDIR)/emu64.h
$(BUILDDIR)/cpu.o: $(SRCDIR)/cpu.c $(INCDIR)/cpu.h $(INCDIR)/memory.h $(INCDIR)/vic.h $(INCDIR)/cia.h
$(BUILDDIR)/memory.o: $(SRCDIR)/memory.c $(INCDIR)/memory.h $(INCDIR)/vic.h $(INCDIR)/cia.h
$(BUILDDIR)/debugger.o: $(SRCDIR)/debugger.c $(INCDIR)/debugger.h $(INCDIR)/cpu.h $(INCDIR)/memory.h $(INCDIR)/vic.h $(INCDIR)/cia.h
$(BUILDDIR)/symbols.o: $(SRCDIR)/symbols.c $(INCDIR)/symbols.h
$(BUILDDIR)/kernal.o: $(SRCDIR)/kernal.c $(INCDIR)/kernal.h $(INCDIR)/memory.h
$(BUILDDIR)/vic.o: $(SRCDIR)/vic.c $(INCDIR)/vic.h
$(BUILDDIR)/cia.o: $(SRCDIR)/cia.c $(INCDIR)/cia.h
$(BUILDDIR)/cli.o: $(SRCDIR)/cli.c $(INCDIR)/cli.h $(INCDIR)/emu64.h
