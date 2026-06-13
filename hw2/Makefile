CC      = gcc
CFLAGS  = -Wall -Wextra -g -pthread
SRCDIR  = src
BUILDDIR = build
TARGET  = $(BUILDDIR)/main

SRCS = $(SRCDIR)/main.c \
       $(SRCDIR)/globals.c \
       $(SRCDIR)/parent.c \
       $(SRCDIR)/data_fetcher.c \
       $(SRCDIR)/analyzer.c \
       $(SRCDIR)/logger.c \
       $(SRCDIR)/alarm_monitor.c \
       $(SRCDIR)/display1.c \
       $(SRCDIR)/display2.c \
       $(SRCDIR)/worker.c \
       $(SRCDIR)/health_monitor.c

.PHONY: list build clean test

list:
	@echo "--- All targets ---"
	@echo "list:   show this help message"
	@echo "build:  build the main executable"
	@echo "clean:  remove built executables and system.log"
	@echo "test:   run a test with 10 clients and 1 server"

build: $(SRCS)
	@mkdir -p $(BUILDDIR)
	$(CC) $(CFLAGS) -o $(TARGET) $^

clean:
	rm -rf $(BUILDDIR) system.log

test: build
	@cd $(CURDIR) && $(TARGET) parent
