.POSIX:
.DELETE_ON_ERROR:

USE_WIRINGPI ?= 0
USE_GPIO ?= 0
USE_FLTO ?= 0

CC   := gcc
LIBS := -lm -ldl -pthread
INCS :=
CFLAGS := $(INCS) -Wall -O3 -flto
DESTDIR :=
PREFIX  := /usr/local
BINDIR  := /bin
DEST    := $(DESTDIR)$(PREFIX)$(BINDIR)

CURSES_CFLAGS := $(shell command -v ncursesw6-config >/dev/null 2>&1 && ncursesw6-config --cflags || echo "")
CURSES_LIBS   := $(shell command -v ncursesw6-config >/dev/null 2>&1 && ncursesw6-config --libs || echo "-lncurses")


QPL_HOME ?= $(CURDIR)
export QPL_HOME

SHAREDIR ?= $(PREFIX)/share/qpl
export SHAREDIR

QPL   := qpl
EDLOG := edlog


ifeq ($(shell uname -n),raspberrypi)
CFLAGS += -D__rpi__
endif

ifeq ($(shell uname -n),raspberrypi)
ifeq ($(USE_WIRINGPI),1)
CFLAGS += -D__rpiwiring__
LIBS += -lwiringPi
endif
endif


ifeq  ($(shell uname -n),raspberrypi)
ifeq ($(USE_GPIO),1)
CFLAGS += -D__rpigpio__
LIBS += -lgpiod
endif
endif


ifeq ($(USE_FLTO),1)
CFLAGS += -flto
endif
ifeq ($(USE_GDB),1)
CFLAGS += -O0 -g
endif

QPL_OBJS := main.o \
	parser.o \
	function.o \
	builtin.o \
	extension.o \
	parallel.o \
	superset.o \
	link.o \
	data.o \
	gbc.o \
	cell.o \
	error.o \
	bignum.o \
	compute.o \
	clp.o \
	edit.o \
	syntax_highlight.o


EDLOG_OBJS := edlog.o syntax_highlight.o


SRC_PROLOG := library/opengl.pl \
	library/plot.pl \
	library/python.pl \
	library/tcltk.pl

OBJ_PROLOG := $(SRC_PROLOG:.pl=.o)


./library/%.o: ./library/%.pl $(QPL) library/compiler.pl jump.h makefile
	# The REPL exits successfully even when the Prolog query fails.
	echo "use_module(compiler),compile_file('./$<'),write(build_ok),nl." | \
	    ./$(QPL) -r | \
	    awk '{print} /^build_ok$$/ {ok=1} END {exit !ok}'
	test -s $@

TARGETS := $(QPL) $(EDLOG)

all: $(TARGETS)


$(QPL): $(QPL_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LIBS)


$(EDLOG): $(EDLOG_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(CURSES_LIBS)

edlog.o: edlog.c edlog.h term.h
	$(CC) $(CFLAGS) -c $< $(CURSES_CFLAGS)


main.o: CFLAGS += -DQPL_SHAREDIR='"$(SHAREDIR)"'
main.o: makefile

%.o: %.c scbm.h
	$(CC) $(CFLAGS) -c $< -o $@


.PHONY: install
install: $(QPL) $(EDLOG)
	mkdir -p $(DEST)
	install -s $(QPL) $(DEST)
	install -s $(EDLOG) $(DEST)
	mkdir -p $(DESTDIR)$(SHAREDIR)/library
	install -m 644 jump.h scbm.h $(DESTDIR)$(SHAREDIR)
	install -m 644 library/*.pl $(wildcard $(OBJ_PROLOG)) $(DESTDIR)$(SHAREDIR)/library


.PHONY: prolog
prolog: $(OBJ_PROLOG)

.PHONY: uninstall
uninstall:
	rm -f $(DEST)/$(QPL) $(DEST)/$(EDLOG)
	rm -f $(addprefix $(DESTDIR)$(SHAREDIR)/,jump.h scbm.h $(wildcard library/*.pl) $(OBJ_PROLOG))

# clean
.PHONY: clean all
clean:
	rm -f *.o $(QPL) $(EDLOG) $(OBJ_PROLOG)


.PHONY: check
check:
	cppcheck --enable=warning,performance,portability --std=c17 --library=posix -j4 .
