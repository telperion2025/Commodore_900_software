/ views.s - the space view of the small-window game (farhauls): 640x256
/ in a fixed frame, with everything drawn at half the scale of the
/ full-size game, so each frame draws about half as many pixels.  The
/ vertical field of view is the same as the full-size game's; the
/ horizontal one is a little wider.
/ (Coherent's as has no operator precedence, so every value is literal.)

VX0	= 192		/ the view's box on screen
VY0	= 128
VX1	= 831
VY1	= 383
VW	= 639		/ VX1 - VX0
VH	= 255		/ VY1 - VY0
VCX	= 512		/ the centre: straight ahead
VCY	= 256
VSH	= 8		/ projection scale 1 << VSH pixels at z = x
VXS	= 2		/ side reject: |x| <= z + z >> 2 (320 / 256)
VDOT	= 7		/ a ship is a dot while R << VDOT < z
VBX0	= 412		/ the player's laser beams start at the bottom
VBX1	= 612
VFAR	= 600		/ beyond this an object is redrawn every other frame
VLOD	= 800		/ beyond this, the plainer models (modelsf)
NDUST	= 8		/ dust specks
VSCN	= 1		/ scanner redrawn when frame & VSCN = 0: every other
VECAP	= 150		/ largest explosion radius, pixels
VEADD	= 2		/ added to it, so a far explosion still shows
