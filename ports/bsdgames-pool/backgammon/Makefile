# Plain make build (macOS: cc + curses)
# Two binaries from shared source: backgammon and teachgammon (the tutorial).
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses

COMMON = common_source/allow.c common_source/board.c common_source/check.c \
         common_source/fancy.c common_source/init.c common_source/odds.c \
         common_source/one.c common_source/save.c common_source/subs.c \
         common_source/table.c
COMMONH = common_source/back.h

all: backgammon teachgammon

backgammon: backgammon/main.c backgammon/extra.c backgammon/move.c backgammon/text.c backgammon/version.c $(COMMON) $(COMMONH)
	$(CC) $(CFLAGS) -Icommon_source -o $@ backgammon/main.c backgammon/extra.c backgammon/move.c backgammon/text.c backgammon/version.c $(COMMON) $(LDLIBS)

teachgammon: teachgammon/teach.c teachgammon/data.c teachgammon/ttext1.c teachgammon/ttext2.c teachgammon/tutor.c $(COMMON) $(COMMONH) teachgammon/tutor.h
	$(CC) $(CFLAGS) -DTEACH_MODE=1 -Icommon_source -o $@ teachgammon/teach.c teachgammon/data.c teachgammon/ttext1.c teachgammon/ttext2.c teachgammon/tutor.c $(COMMON) $(LDLIBS)

clean:
	rm -f backgammon teachgammon

.PHONY: all clean
