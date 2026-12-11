/*
 * Coherent 0.7.3 (C900) stand-in for the BSD interval timer: atc wants
 * update() every sp->update_secs seconds. Coherent has alarm() only,
 * and a caught signal is reset to SIG_DFL when it is delivered, so the
 * handler re-arms itself through atc_rearm().
 */
#include "include.h"

static int	atc_period;

void
atc_timer(first, period)
	int first, period;
{
	atc_period = period;
	if (first <= 0) {
		alarm(0);
		return;
	}
	signal(SIGALRM, update);
	alarm((unsigned) first);
}

void
atc_rearm()
{
	if (atc_period > 0) {
		signal(SIGALRM, update);
		alarm((unsigned) atc_period);
	}
}
