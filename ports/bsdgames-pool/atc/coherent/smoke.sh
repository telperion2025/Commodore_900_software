: smoke run inside Coherent, output goes to smoke.log
tmo 120 ./atc -l
echo atc list status $?
tmo 120 ./atc -s
echo atc score status $?
