# phantasia — status

Tier 4 apex port: the long-running persistent fantasy world (fight.c, interplayer.c, misc.c — the three biggest sources in the whole pool). Two-stage build: `setup` generates the eight persistent data files from monsters.asc; the game then reads/writes them under /usr/local/var/games/phantasia/.

- macOS: `make` (setup + data files + game), `sudo make install`, then `./phantasia`
- Coherent C900: pending — persistent-world state + curses UI; the last and largest rung of the canon
