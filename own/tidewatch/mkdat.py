"""tidewatch.txt -> tidewatch.dat: enciphers @LOG.7 as @LOG.7X (letters +7), checks widths."""
import sys
SHIFT = 7
# Move a letter forward by SHIFT places. The game's unshift() does the
# reverse.
def enc(c):
    if 'A' <= c <= 'Z': return chr((ord(c)-65+SHIFT)%26+65)
    if 'a' <= c <= 'z': return chr((ord(c)-97+SHIFT)%26+97)
    return c
out, sec, bad = [], None, 0  # output lines, current section, 1 after an error
for ln in open(sys.argv[1]).read().split('\n'):
    if ln.startswith('@'):
        sec = ln[1:]
        out.append('@LOG.7X' if sec == 'LOG.7' else ln)
        continue
    # The terminal is 96 columns wide.
    if len(ln) > 94:
        print('too wide (%d) in %s: %s' % (len(ln), sec, ln)); bad = 1
    if any(ord(c) > 126 for c in ln):
        print('non-ascii in %s: %s' % (sec, ln)); bad = 1
    out.append(''.join(enc(c) for c in ln) if sec == 'LOG.7' else ln)
# DECODE rewrites LOG.7 on the screen, so all of it must fit there, with
# room for the lines around it.
lines = [l for l in out]
n7 = 0; on = False
for l in lines:
    if l.startswith('@'): on = l == '@LOG.7X'; continue
    if on: n7 += 1
if n7 > 36: print('LOG.7 too long for one screen:', n7); bad = 1
open(sys.argv[2], 'w').write('\n'.join(out))
sys.exit(bad)
