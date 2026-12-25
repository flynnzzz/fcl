# --- Toolchain and flags ---

CC       := clang
CFLAGS   ?= -Wall -Wextra -Wno-unused-function -std=c11 -g
CPPFLAGS += -I$(SRCDIR)
VALGRIND ?= valgrind
VALFLAGS := -s --track-origins=yes --time-stamp=yes --error-exitcode=1

# --- Directories ---

SRCDIR  := .
TESTDIR := test
BINDIR  := bin
LOGDIR  := log
SHOWDIR := showcase
LOGFILE := $(LOGDIR)/debug.log

# --- Targets ---

APP_TARGETS  := $(addprefix $(BINDIR)/,arraylist arena optional linkedlist)
TEST_TARGETS := $(addprefix $(BINDIR)/,al_test_int al_test_person ar_test ar_test_edge linkedlist)

COMPILE = $(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $<

.DEFAULT_GOAL := all
.PHONY: all clean test al-test ar-test arraylist arena optional

all: $(APP_TARGETS) $(TEST_TARGETS)

test: al-test ar-test

$(BINDIR) $(LOGDIR):
	@mkdir -p $@

# --- Showcase programs (showcase/<name>.c) ---

$(BINDIR)/arraylist: $(SHOWDIR)/arraylist.c $(SRCDIR)/arraylist.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/arena: $(SHOWDIR)/arena.c $(SRCDIR)/arena.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/optional: $(SHOWDIR)/optional.c $(SRCDIR)/arena.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/linkedlist: $(SHOWDIR)/linkedlist.c $(SRCDIR)/arena.h | $(BINDIR)
	$(COMPILE)

# --- Test binaries ---

$(BINDIR)/al_test_int: $(TESTDIR)/arraylist/test_int.c $(SRCDIR)/arraylist.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/al_test_person: $(TESTDIR)/arraylist/test_person.c $(SRCDIR)/arraylist.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/ar_test: $(TESTDIR)/arena/test.c $(SRCDIR)/arena.h $(SRCDIR)/test.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/ar_test_edge: $(TESTDIR)/arena/edge.c $(SRCDIR)/arena.h $(SRCDIR)/test.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/ll_test: $(TESTDIR)/linkedlist/test.c $(SRCDIR)/arena.h $(SRCDIR)/test.h | $(BINDIR)
	$(COMPILE)

# --- Valgrind runs ---

# Run Valgrind over every binary passed in $(1), appending to the log.
define run_valgrind
	@date >> $(LOGFILE)
	@for bin in $(1); do \
		$(VALGRIND) $(VALFLAGS) ./$$bin 2>> $(LOGFILE) || exit $$?; \
	done
endef

al-test: $(BINDIR)/al_test_int $(BINDIR)/al_test_person | $(LOGDIR)
	$(call run_valgrind,$^)

ar-test: $(BINDIR)/ar_test $(BINDIR)/ar_test_edge | $(LOGDIR)
	$(call run_valgrind,$^)

ll-test: $(BINDIR)/ll_test | $(LOGDIR)
	$(call run_valgrind,$^)

# --- Run showcase programs ---

arraylist: $(BINDIR)/arraylist
	./$<

arena: $(BINDIR)/arena
	./$<

optional: $(BINDIR)/optional
	./$<

linkedlist: $(BINDIR)/linkedlist
	./$<

clean:
	rm -rf $(BINDIR)
