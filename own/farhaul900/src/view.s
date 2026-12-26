/ view.s - the space view of the full-size game: the whole top half of
/ the screen.  mk puts this after defs.s; mks uses views.s instead.
/ (Coherent's as has no operator precedence, so every value is literal.)

VX0	= 0		/ the view's box on screen
VY0	= 0
VX1	= 1023
VY1	= 511
VW	= 1023		/ VX1 - VX0
VH	= 511		/ VY1 - VY0
VCX	= 512		/ the centre: straight ahead
VCY	= 256
VSH	= 9		/ projection scale 1 << VSH pixels at z = x
VXS	= 15		/ side reject: |x| <= z + z >> VXS (15: just z)
VDOT	= 8		/ a ship is a dot while R << VDOT < z
VBX0	= 352		/ the player's laser beams start at the bottom
VBX1	= 672
VFAR	= 2500		/ beyond this an object is redrawn every other frame
VLOD	= 32767		/ beyond this, the plainer models (never, here)
NDUST	= 14		/ dust specks
VSCN	= 0		/ scanner redrawn when frame & VSCN = 0: every frame
VECAP	= 300		/ largest explosion radius, pixels
VEADD	= 4		/ added to it, so a far explosion still shows
