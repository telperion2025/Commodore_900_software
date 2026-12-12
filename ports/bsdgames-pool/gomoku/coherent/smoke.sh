: smoke run inside Coherent, output goes to smoke.log
: batch mode: the program plays black, the moves come from smoke.in
tmo 600 ./gomoku -b <smoke.in
echo gomoku status $?
