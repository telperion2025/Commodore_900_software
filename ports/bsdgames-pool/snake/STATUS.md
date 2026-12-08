# snake — status

Tier 2 small-simulation port; adds the writable high-score-file question to the pool (snakerawscores). snscore included for reading the score table. Vendored from ctdk/bsdgames-osx (BSD license).

- macOS: `make`; `sudo make install` creates the score file in /usr/local/var/games (world-writable, per the 1970s way), then `./snake`
- Coherent C900: pending — score-file policy under Coherent is a campaign question
