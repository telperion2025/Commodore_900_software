: mkall - build and install libc900 and every game listed in ./games
: with Coherent cc and make. Logs: kit/build.log, GAME/build.log,
: and one line per game in results.log.
top=`pwd`
R=$top/results.log
echo "mkall start" >$R
df >>$R 2>&1
cd $top/kit
make install >build.log 2>&1
echo "kit status $?" >>$R
for g in `cat $top/games`
do
	cd $top/$g
	make >build.log 2>&1
	s=$?
	make install >>build.log 2>&1
	echo "$g make $s install $?" >>$R
	if test -f smoke.sh
	then
		tmo 300 sh smoke.sh >smoke.log 2>&1
		echo "$g smoke $?" >>$R
	fi
	rm -f *.o
done
cd $top
df >>$R 2>&1
echo "mkall end" >>$R
