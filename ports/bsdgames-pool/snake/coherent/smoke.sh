: smoke run inside Coherent, output goes to smoke.log
tmo 120 ./snake <smoke.in
echo snake status $?
tmo 120 ./snscore
echo snscore status $?
