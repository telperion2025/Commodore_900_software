: smoke run inside Coherent, output goes to smoke.log
: TREKDEBUG makes setup report its steps on stderr
TREKDEBUG=1
export TREKDEBUG
tmo 600 ./trek <smoke.in
echo trek status $?
