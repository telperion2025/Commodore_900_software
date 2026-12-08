# Plain make build (macOS: cc + curses + m)
# Two-stage build, following upstream: a native 'setup' tool generates the data
# files from monsters.asc, then the game binary is linked.
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses -lm

GAME_SRCS = main.c fight.c io.c interplayer.c gamesupport.c misc.c phantglobs.c

setup: setup.c phantglobs.c
	$(CC) $(CFLAGS) -o $@ setup.c phantglobs.c -lm

# setup writes the data files (characs gold lastdead mess monsters motd scoreboard void)
run-setup: setup monsters.asc
	./setup -m monsters.asc

phantasia: $(GAME_SRCS) include.h macros.h phantdefs.h phantglobs.h phantstruct.h pathnames.h
	$(CC) $(CFLAGS) -o $@ $(GAME_SRCS) $(LDLIBS)

# upstream installs the generated data files to /usr/local/var/games/phantasia/
install:
	mkdir -p /usr/local/var/games/phantasia
	cp characs gold lastdead mess monsters motd scoreboard void /usr/local/var/games/phantasia/
	chmod 660 /usr/local/var/games/phantasia/*

all: setup run-setup phantasia

clean:
	rm -f setup phantasia

.PHONY: all install clean run-setup
