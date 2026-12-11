# gen.py - writes data.c: textures, sprites, weapon art, HUD words.
# Theme: Undertow, a drowned clifftop abbey.
from PIL import Image, ImageDraw

TEX = [
 ("dressed stone, staggered joints",
  ["eeee3eee","eeee3eee","33333333","3eeeeee3","3eeeeee3","33333333","eeee3eee","eeee3eee"]),
 ("oak panelling",
  ["22222222","c9c9c9c9","cac9cac9","c9c9c9c9","c9cac9ca","c9c9c9c9","c9c9c9c9","22222222"]),
 ("sea-cave rock",
  ["aa9caaba","9cbaa9ca","baa8caab","ac9aabca","a9bca9ab","caab9aca","9acbaa9c","abaca9ba"]),
 ("lancet window",
  ["eee44eee","ee4224ee","e422224e","e42g224e","e422g24e","e422224e","e444444e","eeeeeeee"]),
 ("tapestry on stone",
  ["eee11eee","ee1661ee","ee1g61ee","ee1661ee","ee16g1ee","ee1111ee","eee11eee","eeeeeeee"]),
 ("iron grille",
  ["40404040","40404040","00000000","40404040","40404040","00000000","40404040","40404040"]),
 ("stair to the light (the way out)",
  ["22222222","2gggggg2","2g2222g2","2g2gg2g2","2g2gg2g2","2g2222g2","2gggggg2","22222222"]),
 ("door, oak planks and iron bands",
  ["2a8a8a82","2a8a8a82","20000002","2a8a8a82","2a8a8g82","2a8a8a82","20000002","2a8a8a82"]),
]

# 16x16 sprites: '.' clear, 0-9 a-g shade
SPR = {}
SPR['hound_a'] = [
"................","................","................","................",
"................","................",
"..00........00..",
".0cc0......0cc0.",
".0cc00000000cc0.",
"..0cccccccccc0..",
"..0c0g0cc0g0c0..",
"..0cccc00cccc0..",
"...0c0cccc0c0...",
"...0c000000c0...",
"..0c0......0c0..",
"..000......000.."]
SPR['hound_b'] = SPR['hound_a'][:14] + [
"...0c0....0c0...",
"...000....000..."]
SPR['hound_bite'] = SPR['hound_a'][:11] + [
"..0cc0gggg0cc0..",
"...0c0g00g0c0...",
"...0c000000c0...",
"..0c0......0c0..",
"..000......000.."]
SPR['hound_dead'] = ["................"]*11 + [
"................",
"....00.000......",
"...0c80c8c00....",
"..0c8c0888cc0...",
".00000000000000."]
SPR['bell'] = [
"......0000......",
".....0cccc0.....",
"....0cc88cc0....",
"....0c8888c0....",
"...0cc8888cc0...",
"...0c888888c0...",
"..0cc000000cc0..",
"..0c0g8888g0c0..",
"..0cc000000cc0..",
".0cc88888888cc0.",
".00000000000000.",
"......0880......",
"......0880......",
".....008800.....",
"....00888800....",
"...0000000000..."]
SPR['bell_fire'] = SPR['bell'][:6] + [
"..0cc000000cc0..",
"..0c0gggggg0c0..",
"..0cc0gggg0cc0..",
".0cc88888888cc0."] + SPR['bell'][10:]
SPR['bell_dead'] = ["................"]*9 + [
"................",
"..........00....",
"...0000..0880...",
"..0c88c00888800.",
".0c8888c0000000.",
".0cc0000c0......",
"0000000000000..."]
SPR['warden_a'] = [
".....000000.....",
"....0cccccc0....",
"....0c0gg0c0....",
"....0cccccc0....",
"..000c0000c000..",
".0cc0cccccc0cc0.",
".0c00c8888c00c0.",
".0c0cc8gg8cc0c0.",
".0c00c8888c00c0.",
".00..0cccc0..00.",
"....0cc00cc0....",
"....0c0..0c0....",
"....0c0..0c0....",
"....0c0..0c0....",
"...0cc0..0cc0...",
"...0000..0000..."]
SPR['warden_b'] = SPR['warden_a'][:11] + [
"....0c0..0c0....",
"...0c0....0c0...",
"...0c0....0c0...",
"..0cc0....0cc0..",
"..0000....0000.."]
SPR['warden_fire'] = [
".....000000.....",
"....0cccccc0....",
"....0cgggggc0...",
"....0cccccc0....",
"..000c0000c000..",
".0cc0cccccc0cc0.",
"0gg00c8888c00c0.",
"0gg0cc8gg8cc0c0.",
".0000c8888c00c0.",
".....0cccc0..00."] + SPR['warden_a'][10:]
SPR['warden_dead'] = ["................"]*10 + [
"................",
"......000.......",
"....00ccc000....",
"...0c8888ccc0...",
"..0c0gg0c88cc0..",
".00000000000000."]
SPR['tonic'] = ["................"]*9 + [
".......00.......",
".......cc.......",
"......0cc0......",
".....0gggg0.....",
".....0g88g0.....",
".....0gggg0.....",
"......0000......"]
SPR['oil'] = ["................"]*9 + [
"................",
"......0000......",
".....0cccc0.....",
"....0c8888c0....",
"....0c8gg8c0....",
"....0c8888c0....",
".....000000....."]
SPR['key'] = ["................"]*11 + [
"................",
"..000...........",
".0g.g000000000..",
"..000.....0.0...",
"................"]
SPR['relic'] = ["................"]*9 + [
"....00000000....",
"....0gggggg0....",
".....0gggg0.....",
"......0gg0......",
".......00.......",
"......0gg0......",
".....000000....."]

ORDER = ['hound_a','hound_b','hound_bite','hound_dead',
         'bell','bell','bell_fire','bell_dead',
         'warden_a','warden_b','warden_fire','warden_dead',
         'tonic','oil','key','relic']
BASE = [0, 4, 8, 12, 13, 14, 15]   # first image per kind

for k in SPR:
    assert len(SPR[k]) == 16, (k, len(SPR[k]))
    for r in SPR[k]:
        assert len(r) == 16, (k, r)

# weapon art, 64x40: '.' clear, 0 black, 8 grey, g white
def canvas():
    im = Image.new('L', (64, 40), 0)    # 0 = clear
    return im, ImageDraw.Draw(im)
B, G, W = 1, 2, 3   # black, grey, white

def bow(firing):
    im, d = canvas()
    # stock running up the middle, toward the view centre
    d.polygon([(26,40),(38,40),(35,14),(29,14)], fill=B)
    d.polygon([(28,40),(36,40),(34,16),(30,16)], fill=G)
    # the bow arms
    d.line([(4,20),(32,13),(60,20)], fill=B, width=5)
    d.line([(4,20),(32,13),(60,20)], fill=W, width=2)
    # string
    if firing:
        d.line([(5,21),(32,16),(59,21)], fill=W, width=1)
    else:
        d.line([(5,21),(32,26),(59,21)], fill=W, width=1)
        d.line([(32,26),(32,6)], fill=B, width=3)     # bolt
        d.line([(32,25),(32,7)], fill=W, width=1)
    # hands
    d.ellipse([(18,30),(30,40)], fill=B); d.ellipse([(20,32),(28,40)], fill=G)
    d.ellipse([(34,30),(46,40)], fill=B); d.ellipse([(36,32),(44,40)], fill=G)
    if firing:
        d.line([(32,10),(32,0)], fill=W, width=1)
    return im

def lamp(firing):
    im, d = canvas()
    # arm from the right
    d.polygon([(44,40),(60,40),(50,26),(40,28)], fill=B)
    d.polygon([(46,40),(57,40),(49,28),(42,30)], fill=G)
    # lantern
    d.rectangle([(30,12),(46,30)], fill=B)
    d.rectangle([(32,14),(44,28)], fill=W if firing else G)
    d.line([(38,14),(38,28)], fill=B, width=1)
    d.polygon([(30,12),(46,12),(38,5)], fill=B)
    d.ellipse([(35,1),(41,7)], outline=B)
    if firing:
        for a in range(0, 360, 30):
            import math
            x = 38 + int(16*math.cos(math.radians(a))); y = 20 + int(14*math.sin(math.radians(a)))
            d.line([(38,20),(x,y)], fill=W, width=1)
    return im

def rows(im):
    out = []
    for y in range(40):
        s = ''
        for x in range(64):
            v = im.getpixel((x, y))
            s += '.0' [v] if v < 2 else ('8' if v == 2 else 'g')
        out.append(s)
    return out

WPN = [rows(bow(0)), rows(bow(1)), rows(lamp(0)), rows(lamp(1))]

HUD = ["HP ", "OIL ", "KEYS ", "FLOOR ", "BOW", "LAMP"]

TITLE = ["UNDERTOW",
 "CALDERHOLM ISLAND, NOVEMBER 1851.",
 "THE ABBEY BELL HAS BEEN SILENT NINE WEEKS.",
 "IN FOG THE BOATS CANNOT FIND THE HARBOUR,",
 "AND FOUR HAVE BEEN LOST. YOU MEAN TO RING IT.",
 "",
 "W S  WALK    A D  TURN    , .  SIDESTEP",
 "SPACE  SHOOT    E  OPEN DOORS, CLIMB STAIRS",
 "1  CROSSBOW    2  LANTERN    Q  QUIT",
 "",
 "PRESS SPACE"]
DEAD = ["DROWNED",
 "THE KEEPERS CARRY YOU DOWN TO THE",
 "UNDERCROFT, AS THEY CARRIED HER.",
 "THE TIDE COMES IN. THE HOUSE IS KEPT.",
 "",
 "PRESS SPACE"]
WIN = ["THE BELL RINGS",
 "YOU CUT THE VEIL AWAY AND THE BRONZE SPEAKS,",
 "LOUD ENOUGH TO SHAKE THE TOWER. ONE BY ONE",
 "THE KEEPERS RUN DOWN, AND STOP.",
 "BY DAWN THE BOATS ARE IN THE HARBOUR.",
 "",
 "SOME OF THE MEN SWEAR THEY HEARD A WOMAN'S",
 "VOICE IN THE BELL, CALLING THEM HOME.",
 "",
 "PRESS SPACE"]
# one journal card before each floor
FLOORS = [
 ["THE SEA GATE", "THE FIRST FLOOR", "",
  "THE TIDE IS ALREADY IN THE GATEHOUSE.",
  "PINNED TO THE DOOR, IN A FINE HAND:",
  "'TURN BACK. THE HOUSE IS KEPT.'",
  "SIR AMBROSE VELL MADE CLOCKS ONCE, BY",
  "ROYAL WARRANT. THE VILLAGE SAYS HE MADE",
  "SOMETHING ELSE AFTER HIS WIFE DROWNED.",
  "IN THE DARK WATER, BRASS PAWS PAD CLOSER.",
  "", "PRESS SPACE"],
 ["THE UNDERCROFT", "THE SECOND FLOOR", "",
  "A PAGE OF SIR AMBROSE'S JOURNAL:",
  "'MARCH. ELEANOR WAS COMING HOME BY BOAT",
  "WHEN THE FOG CAME DOWN. THE BELL RANG ALL",
  "NIGHT. THE MEN WENT OUT, AND CAME BACK",
  "EMPTY. THE SEA GAVE HER BACK ON THE THIRD",
  "DAY.' PRESSED IN THE PAGE IS A LOCK OF",
  "FAIR HAIR, TIED WITH BLACK RIBBON.",
  "", "PRESS SPACE"],
 ["THE CLOISTER", "THE THIRD FLOOR", "",
  "'MAY. I HAVE BEGUN THE KEEPERS. HOUNDS",
  "FIRST, FOR THEY NEED NO SLEEP. THEN THE",
  "BELLS THAT WATCH THE DOORS. THE HOUSE",
  "SHALL BE KEPT AS SHE KEPT IT, AND NO ONE",
  "SHALL COME TO TAKE HER FROM ME.'",
  "",
  "THE CHAPEL YARD HAS NO NEW STONE.",
  "", "PRESS SPACE"],
 ["THE SCRIPTORIUM", "THE FOURTH FLOOR", "",
  "'AUGUST. SHE SPEAKS IN THE BELL. WHEN THE",
  "WIND IS IN THE EAST I HEAR HER IN THE",
  "BRONZE, PLAIN AS LIFE. IF IT IS RUNG, THE",
  "SOUND GOES OUT OVER THE WATER, AND SHE",
  "GOES WITH IT. I HAVE BOUND THE CLAPPER.",
  "LET THE BOATS FIND THEIR OWN WAY HOME.'",
  "", "PRESS SPACE"],
 ["THE CHAPTER HOUSE", "THE FIFTH FLOOR", "",
  "'SEPTEMBER. THE WARDENS ARE DONE. I GAVE",
  "THEM MY OWN FACE, SO THAT SHE WILL KNOW",
  "WHO GUARDS HER. I AM GROWN VERY TIRED.",
  "WHEN I AM GONE THEY WILL WIND ONE ANOTHER,",
  "AND THE HOUSE WILL BE KEPT FOR EVER.'",
  "",
  "THE LAST PAGES ARE BLURRED WITH SEA WATER.",
  "", "PRESS SPACE"],
 ["THE BELL TOWER", "THE LAST FLOOR", "",
  "THE STAIR CLIMBS INTO THE WIND. HIGH ABOVE",
  "HANGS THE GREAT BELL, ITS CLAPPER BOUND",
  "IN A BRIDAL VEIL. BENEATH IT, IN A CHAIR,",
  "SITS SIR AMBROSE, LONG DEAD, HIS WATCH",
  "STOPPED AT NINE. FAR BELOW IN THE FOG, A",
  "BOAT'S HORN CALLS, AND NO ONE ANSWERS.",
  "", "PRESS SPACE"],
]

o = []
o.append('/*\n * data.c - art for Undertow (generated by art/gen.py; edit that).\n'
         ' * Shades: 0 black .. g (16) white; \'.\' transparent.\n */\n#include "ray.h"\n')
o.append('char *textab[NTEX][8] = {')
for name, t in TEX:
    o.append('\t/* %s */\n\t{ %s },' % (name, ', '.join('"%s"' % r for r in t)))
o.append('};\n')
# sprites packed two pixels a byte: nibble = shade*14/16 rounded, 15 clear
def nib(c):
    if c == '.': return 15
    v = int(c, 17)
    return (v * 14 + 8) // 16
o.append('unsigned char sprpix[%d][16][8] = {' % len(ORDER))
for k in ORDER:
    rows = []
    for r in SPR[k]:
        rows.append('{' + ','.join('0x%x%x' % (nib(r[2*i]), nib(r[2*i+1])) for i in range(8)) + '}')
    o.append('\t/* %s */\n\t{ %s },' % (k, ',\n\t  '.join(rows)))
o.append('};\n')
o.append('int sprbase[NKIND] = { %s };\n' % ', '.join(map(str, BASE)))
# weapon as ready-made mask and bits: [frame][row][byte]
def wbytes(w, want):
    out = []
    for y, r in enumerate(w):
        row = []
        for bx in range(8):
            v = 0
            for i in range(8):
                x = bx * 8 + i; c = r[x]
                if c == '.': continue
                if want == 'm' or c == 'g' or (c == '8' and (x + y) & 1):
                    v |= 0x80 >> i
            row.append(v)
        out.append(row)
    return out
for nm, want in (('wmask', 'm'), ('wbits', 'b')):
    o.append('unsigned char %s[4][40][8] = {' % nm)
    for w in WPN:
        o.append('\t{\n%s\n\t},' % ',\n'.join('\t{' + ','.join('0x%02x' % v for v in row) + '}' for row in wbytes(w, want)))
    o.append('};\n')
o.append('char *hudword[] = { %s };' % ', '.join('"%s"' % h for h in HUD))
for i, t in enumerate(FLOORS):
    assert len(t[0]) <= 22 and len(t) <= 14, t[0]
    for l in t: assert len(l) <= 46, l
    o.append('static char *fl%d[] = {\n%s,\n\t0\n};' % (i, ',\n'.join('\t"%s"' % l.replace('"', '\\"') for l in t)))
o.append('char **floortext[] = { %s };' % ', '.join('fl%d' % i for i in range(len(FLOORS))))
for nm, t in (('titletext', TITLE), ('deadtext', DEAD), ('wintext', WIN)):
    for l in t: assert len(l) <= 46, l
    o.append('char *%s[] = {\n%s,\n\t0\n};' % (nm, ',\n'.join('\t"%s"' % l for l in t)))
open('data.c', 'w').write('\n'.join(o) + '\n')

# preview sheet
P = Image.new('L', (16*16*4, 16*4+40*4+8), 40)
for i, k in enumerate(ORDER):
    for y, r in enumerate(SPR[k]):
        for x, c in enumerate(r):
            if c != '.':
                v = int(c, 17) if c in '0123456789abcdefg' else 0
                P.paste(int(v*255/16), (i*64+x*4, y*4, i*64+x*4+4, y*4+4))
for i, w in enumerate(WPN):
    for y, r in enumerate(w):
        for x, c in enumerate(r):
            if c != '.':
                P.paste({'0':0,'8':128,'g':255}[c], (i*260+x*4, 72+y*4, i*260+x*4+4, 72+y*4+4))
P.save('art-preview.png')
