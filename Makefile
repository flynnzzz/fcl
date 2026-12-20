CC = gcc
CFLAGS = -Wall -Wextra -Wno-unused-function -std=c11
SRCDIR = .
TESTDIR = test
BINDIR = bin
VALFLAGS = -s --track-origins=yes --time-stamp=yes
LOGDIR = ./log
LOGFILE = $(LOGDIR)/debug.log

.PHONY: clean
clean:
	rm -rf $(BINDIR)/*

# --- Arraylist ---

$(BINDIR)/arraylist: $(SRCDIR)/arraylist.c $(SRCDIR)/arraylist.h
	@mkdir -p $(BINDIR)
	$(CC) $(CFLAGS) -o $(BINDIR)/arraylist $(SRCDIR)/arraylist.c

$(BINDIR)/al_test_int: $(TESTDIR)/arraylist/test_int.c $(SRCDIR)/arraylist.h
	@mkdir -p $(BINDIR)
	$(CC) $(CFLAGS) -I$(SRCDIR) -o $(BINDIR)/al_test_int $(TESTDIR)/arraylist/test_int.c

$(BINDIR)/al_test_person: $(TESTDIR)/arraylist/test_person.c $(SRCDIR)/arraylist.h
	@mkdir -p $(BINDIR)
	$(CC) $(CFLAGS) -I$(SRCDIR) -o $(BINDIR)/al_test_person $(TESTDIR)/arraylist/test_person.c

arraylist: clean $(BINDIR)/arraylist
	./$(BINDIR)/arraylist

al-test: clean $(BINDIR)/al_test_int $(BINDIR)/al_test_person
	@mkdir -p $(LOGDIR)
	@date >> $(LOGFILE)
	valgrind $(VALFLAGS) ./$(BINDIR)/al_test_int 2>> $(LOGFILE)
	valgrind $(VALFLAGS) ./$(BINDIR)/al_test_person 2>> $(LOGFILE)

# --- Arena ---

$(BINDIR)/arena: $(SRCDIR)/arena.c $(SRCDIR)/arena.h
	@mkdir -p $(BINDIR)
	$(CC) $(CFLAGS) -o $(BINDIR)/arena $(SRCDIR)/arena.c

$(BINDIR)/ar_test: $(TESTDIR)/arena/test.c $(SRCDIR)/arena.h
	@mkdir -p $(BINDIR)
	$(CC) $(CFLAGS) -I$(SRCDIR) -o $(BINDIR)/ar_test $(TESTDIR)/arena/test.c

arena: clean $(BINDIR)/arena
	./$(BINDIR)/arena

ar-test: clean $(BINDIR)/ar_test
	@mkdir -p $(LOGDIR)
	@date >> $(LOGFILE)
	valgrind $(VALFLAGS) ./$(BINDIR)/ar_test 2>> $(LOGFILE)

# --- Optional ---

$(BINDIR)/optional: $(SRCDIR)/optional.c $(SRCDIR)/optional.h
	@mkdir -p $(BINDIR)
	$(CC) $(CFLAGS) -o $(BINDIR)/optional $(SRCDIR)/optional.c

optional: clean $(BINDIR)/optional
	./$(BINDIR)/optional
