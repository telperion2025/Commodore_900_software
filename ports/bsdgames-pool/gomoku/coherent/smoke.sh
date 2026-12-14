: smoke run inside Coherent, output goes to smoke.log
: batch mode with -d, the program plays black and logs its progress,
: the moves come from smoke.in
tmo 600 ./gomoku -b -d <smoke.in
echo gomoku status $?
