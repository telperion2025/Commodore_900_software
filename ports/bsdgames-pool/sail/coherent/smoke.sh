: smoke run inside Coherent, output goes to smoke.log
: the setup answers go through stdio, the play keys come later to curses
SAILNAME=Smoke
export SAILNAME
TERM=vt100
export TERM
tmo 120 ./sail -s
echo sail log status $?
{ echo 0; echo 0; echo r; echo r; sleep 20; echo v; sleep 10; echo Q; } | tmo 90 ./sail
echo sail status $?
sleep 10
tmo 120 ./sail -s
echo sail log status $?
rm -f /tmp/sailsink.0 /tmp/saillock.0
