: smoke run inside Coherent, output goes to smoke.log
: phantasia plays only on a terminal - these are its listing modes
tmo 120 ./phantasia -m </dev/null
echo phantasia monsters status $?
tmo 120 ./phantasia -b </dev/null
echo phantasia scores status $?
tmo 120 ./phantasia -a </dev/null
echo phantasia users status $?
ls -l /usr/games/lib/phantasia
