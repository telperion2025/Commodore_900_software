: smoke run inside Coherent, output goes to smoke.log
tmo 120 ./canfield <smoke.in
echo canfield status $?
tmo 120 ./cfscores
echo cfscores status $?
