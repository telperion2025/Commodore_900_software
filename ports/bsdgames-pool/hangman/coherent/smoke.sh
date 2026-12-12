: smoke run inside Coherent, output goes to smoke.log
: hangman reads the word list from its installed place
tmo 120 ./hangman <smoke.in
echo hangman status $?
