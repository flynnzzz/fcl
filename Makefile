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

APP_TARGETS  := $(addprefix $(BINDIR)/,arrayview arena optional listview stringtype)
TEST_TARGETS := $(addprefix $(BINDIR)/,av_test_int av_test_person ar_test ar_test_edge lv_test)

COMPILE = $(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $<

.DEFAULT_GOAL := all
.PHONY: all clean test al-test ar-test arrayview arena optional listview stringtype

all: $(APP_TARGETS) $(TEST_TARGETS)

test: av-test ar-test lv-test

$(BINDIR) $(LOGDIR):
	@mkdir -p $@

# --- Showcase programs (showcase/<name>.c) ---

$(BINDIR)/arrayview: $(SHOWDIR)/arrayview.c $(SRCDIR)/arrayview.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/arena: $(SHOWDIR)/arena.c $(SRCDIR)/arena.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/optional: $(SHOWDIR)/optional.c $(SRCDIR)/arena.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/listview: $(SHOWDIR)/listview.c $(SRCDIR)/arena.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/strtype: $(SHOWDIR)/strtype.c $(SRCDIR)/arena.h | $(BINDIR)
	$(COMPILE)

# --- Test binaries ---

$(BINDIR)/av_test_int: $(TESTDIR)/arrayview/test_int.c $(SRCDIR)/arrayview.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/av_test_person: $(TESTDIR)/arrayview/test_person.c $(SRCDIR)/arrayview.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/ar_test: $(TESTDIR)/arena/test.c $(SRCDIR)/arena.h $(SRCDIR)/test.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/ar_test_edge: $(TESTDIR)/arena/edge.c $(SRCDIR)/arena.h $(SRCDIR)/test.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/lv_test: $(TESTDIR)/listview/test.c $(SRCDIR)/arena.h $(SRCDIR)/test.h | $(BINDIR)
	$(COMPILE)

$(BINDIR)/lv_test_edge: $(TESTDIR)/listview/edge.c $(SRCDIR)/arena.h $(SRCDIR)/test.h | $(BINDIR)
	$(COMPILE)

# --- Valgrind runs ---

# Run Valgrind over every binary passed in $(1), appending to the log.
define run_valgrind
	@date >> $(LOGFILE)
	@for bin in $(1); do \
		$(VALGRIND) $(VALFLAGS) ./$$bin 2>> $(LOGFILE) || exit $$?; \
	done
endef

av-test: $(BINDIR)/av_test_int $(BINDIR)/av_test_person | $(LOGDIR)
	$(call run_valgrind,$^)

ar-test: $(BINDIR)/ar_test $(BINDIR)/ar_test_edge | $(LOGDIR)
	$(call run_valgrind,$^)

lv-test: $(BINDIR)/lv_test $(BINDIR)/lv_test_edge | $(LOGDIR)
	$(call run_valgrind,$^)

# --- Run showcase programs ---

arrayview: $(BINDIR)/arrayview
	./$<

arena: $(BINDIR)/arena
	./$<

optional: $(BINDIR)/optional
	./$<

listview: $(BINDIR)/listview
	./$<

strtype: $(BINDIR)/strtype
	./$<

clean:
	rm -rf $(BINDIR)
