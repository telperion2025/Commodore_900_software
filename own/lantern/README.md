# Lantern Line

An original cave-rescue action game for Coherent on the Commodore 900
hi-res screen (1024x800, 1 bit per pixel). A flash flood has trapped
survey crews deep in a limestone mine: Wren Halloway goes down on a rope
line, clips each crew on and hauls them back up to her lantern before the
water rises. Five caverns, pitons and rope swings, a rock hammer,
crumbling ledges, falling stalactites, steam vents, bats and blind
crickets. Every line of code and every pixel is new.

## Files

| file | what |
|---|---|
| `lantern.c` | the game: physics, rope, enemies, flood, drawing, screens |
| `gk.c`, `gk.h` | gamekit: hi-res output, raw non-blocking keys, pacing, 5x7 font |
| `gkhost.c`, `hostbot.c` | host-only: in-memory screen with PBM dumps, scripted keys, autopilot |
| `mkgfx.py` | makes `gfx.c`/`gfx.h` (sprites from ASCII art, procedural tiles) |
| `levels.py` | the cavern maps; makes `levels.c`, `--check` proves each cavern can be finished |
| `autoroute.py` | turns the checker's route into autopilot steps |
| `mb.c` | micro benchmarks (write/seek/copy costs under Coherent cc) |
| `cychot.py` | maps the CI cycle profile to functions via the l.out symbols |
| `build.sh` | the Coherent build (`sh build.sh`, writes `cc.log`) |

`gfx.c` and `levels.c` are generated but committed, so Coherent needs
only the C.

## Build

On the C900, in this directory: `sh build.sh` (runs `cc -O -i`, separate
code and data). The CI build and benchmark live in `Commodore_900_V3`
(`tools/mkgamekit.pas`, `tools/games/lantern.script`, workflow
`lantern.yml`, branch `games/lantern`); it checks out this branch and
publishes the screens, log and finished game disk to `lantern-out`.

Host test build (game logic only):

    sh host.sh /tmp/lantern
    printf '2 _\n5 x\n' > keys.txt
    GKSCRIPT=keys.txt /tmp/lantern          # PBM shots from '!name' lines
    python3 autoroute.py 1 > r1.txt          # autopilot for cavern 1
    GKGOD=1 GKSCRIPT=keys.txt GKBOT=r1.txt /tmp/lantern 1

## Play

Run `lantern` as root (it needs the frame buffer). `lantern 3` starts at
cavern 3; `lantern -b N` is the N-frame timing benchmark.

Keys: A/D walk and swing, W/S climb and lower, SPACE fires a piton or
lets go, H hammer, S+H dig down, P pause, Q quit.
