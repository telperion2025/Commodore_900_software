: smoke run inside Coherent, output goes to smoke.log
: mille gives up after a hundred empty reads at the end of the input
tmo 120 ./mille <smoke.in
echo mille status $?
