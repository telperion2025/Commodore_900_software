/ defs.s - Farhaul shared constants. The build puts this file in front
/ of every module (Coherent's as has no include directive).

NOBJ	= 12		/ object slots
OSZ	= 64		/ bytes per object record
MAXL	= 48		/ lines kept per object for erasing
LSZ	= 384		/ MAXL * 8

/ object record
O_TYPE	= 0		/ byte: model number, 0xFF = empty slot
O_FL	= 1		/ byte: flags
O_X	= 2		/ long: position in the player's frame
O_Y	= 6		/   x right, y up, z ahead
O_Z	= 10
O_NX	= 14		/ nose vector, 1.14 fixed point
O_NY	= 16
O_NZ	= 18
O_RX	= 20		/ roof vector
O_RY	= 22
O_RZ	= 24
O_SX	= 26		/ side vector (= roof x nose)
O_SY	= 28
O_SZ	= 30
O_SPD	= 32		/ word: speed, units a frame
O_RR	= 34		/ word: own roll rate, 0.16 radians a frame
O_PR	= 36		/ word: own pitch rate
O_EN	= 38		/ word: energy
O_NL	= 40		/ word: lines on screen (for erasing)
O_AI	= 42		/ byte: behaviour
O_AG	= 43		/ byte: aggression
O_TG	= 44		/ byte: target slot
O_TM	= 45		/ byte: timer
O_EX	= 46		/ byte: explosion frame, 0 = none
O_CG	= 47		/ byte: cargo carried
O_R	= 48		/ word: radius (from the model)
O_BX0	= 50		/ words: the box around the lines on screen
O_BY0	= 52
O_BX1	= 54
O_BY1	= 56
O_LC	= 58		/ word: cost of erasing them line by line
O_DW	= 60		/ byte: lines changed this frame, draw them

/ flags
F_PLANET = 1		/ draw as a circle (planet, sun)
F_SUN	= 2
F_HOST	= 4		/ hostile to the player
F_FIRE	= 8		/ firing its laser this frame

/ models (tools/mkships.py order)
T_KESTREL = 0
T_MULE	= 1
T_WASP	= 2
T_LANCER = 3
T_CORSAIR = 4
T_DRIFTER = 5
T_SHARD	= 6
T_CAN	= 7
T_DART	= 8
T_HUB	= 9
T_POD	= 10
T_KITE	= 11
T_PLANET = 32
T_SUN	= 33
T_HUD	= 34		/ the crosshair and the player's laser beams

/ behaviours (O_AI)
AI_NONE	= 0
AI_TRADER = 1
AI_PIRATE = 2
AI_POLICE = 3
AI_MISSILE = 4
AI_CAN	= 5

NEAR	= 8		/ near clipping plane
FAR	= 15000		/ wireframe range; dots beyond
GUARD	= 4		/ 3D guard band: |x|,|y| <= 16 z  (shift)
