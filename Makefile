# --- Toolchain and flags ---

CC       := gcc
CFLAGS   ?= -Wall -Wextra -Wno-unused-function -std=c11
VALGRIND ?= valgrind
VALFLAGS := -s --track-origins=yes --time-stamp=yes

# --- Directories ---

SRCDIR  := .
TESTDIR := test
BINDIR  := bin
LOGDIR  := log
LOGFILE := $(LOGDIR)/debug.log

CPPFLAGS ?= -I$(SRCDIR)

# --- Targets ---

APP_TARGETS  := $(addprefix $(BINDIR)/,arraylist arena optional)
TEST_TARGETS := $(addprefix $(BINDIR)/,al_test_int al_test_person ar_test ar_test_edge)

.DEFAULT_GOAL := all
.PHONY: all clean test arraylist arena optional al-test ar-test

all: $(APP_TARGETS) $(TEST_TARGETS)

$(BINDIR) $(LOGDIR):
	@mkdir -p $@

# Build any standalone program from $(SRCDIR)/<name>.c and its header.
$(BINDIR)/%: $(SRCDIR)/%.c $(SRCDIR)/%.h | $(BINDIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $<

# Extra dependency: optional.c includes arena.h.
$(BINDIR)/optional: $(SRCDIR)/arena.h

# Declare test sources and their header dependencies.
$(BINDIR)/al_test_int:    $(TESTDIR)/arraylist/test_int.c    $(SRCDIR)/arraylist.h
$(BINDIR)/al_test_person: $(TESTDIR)/arraylist/test_person.c $(SRCDIR)/arraylist.h
$(BINDIR)/ar_test:        $(TESTDIR)/arena/test.c 					 $(SRCDIR)/arena.h $(SRCDIR)/test.h
$(BINDIR)/ar_test_edge:   $(TESTDIR)/arena/edge.c			 			 $(SRCDIR)/arena.h $(SRCDIR)/test.h

# One shared recipe for all test binaries declared above.
$(TEST_TARGETS): | $(BINDIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $<

# Run Valgrind over every test binary passed in $(1), appending to the log.
define run_valgrind
	@date >> $(LOGFILE)
	for binary in $(1); do \
		$(VALGRIND) $(VALFLAGS) ./$$binary 2>> $(LOGFILE) || exit $$?; \
	done
endef

al-test: $(BINDIR)/al_test_int $(BINDIR)/al_test_person | $(LOGDIR)
	$(call run_valgrind,$^)

ar-test: $(BINDIR)/ar_test $(BINDIR)/ar_test_edge | $(LOGDIR)
	$(call run_valgrind,$^)

test: al-test ar-test

arraylist: $(BINDIR)/arraylist
	./$<

arena: $(BINDIR)/arena
	./$<

optional: $(BINDIR)/optional
	./$<

clean:
	rm -rf $(BINDIR)/*
