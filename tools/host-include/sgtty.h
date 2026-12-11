/*
 * Host-side stand-in for Coherent 0.7.3's <sgtty.h>, used only by the
 * ports-build gcc dialect gate (modern glibc no longer ships sgtty.h).
 * Field names and values match the Coherent header as listed in-emulator
 * (Commodore_900_V3 gemmouse CI run 48875578196: B1200 = 9, RAW =
 * RAWIN|RAWOUT). The real build uses Coherent's own header.
 */
#ifndef SGTTY_H
#define SGTTY_H
struct sgttyb {
	char sg_ispeed;
	char sg_ospeed;
	char sg_erase;
	char sg_kill;
	int sg_flags;
};
#define RAWIN	0x0020
#define RAWOUT	0x0040
#define RAW	(RAWIN|RAWOUT)
#define B1200	9
/* Coherent's header makes these macros (#define with arguments), so
   ports must not declare them; the host stand-in supplies them. */
int gtty();
int stty();
#endif
