: mkall - build and install libc900 and the BSD games with Coherent cc
: and make. Logs: kit/build.log, GAME/build.log, GAME/smoke.log, and one
: line per game in results.log.
:   sh mkall              every game listed in ./games
:   sh mkall GAME...      just those games
:   sh mkall -c GAME...   and then delete the files of each game but its logs,
:                         - a build over 30 minutes is stopped and logged
:                         for a root filesystem too small to hold every
:                         source tree at once - the CI build does this
top=`pwd`
R=$top/results.log
clean=no
if test "$1" = "-c"
then
	clean=yes
	shift
fi
list="$*"
if test -z "$list"
then
	list=`cat $top/games`
fi
echo "mkall start: $list" >>$R
df >>$R 2>&1
if test $clean = no -o ! -f /usr/lib/libc900.a
then
	cd $top/kit
	make install >build.log 2>&1
	echo "kit status $?" >>$R
fi
for g in $list
do
	cd $top/$g
	echo "$g start" >>$R
	sync
	tmo 1800 make </dev/null >build.log 2>&1
	s=$?
	size $g >>build.log 2>&1
	tmo 600 make install </dev/null >>build.log 2>&1
	echo "$g make $s install $?" >>$R
	sync
	if test -f smoke.sh
	then
		: stdin is /dev/null - tmo kills the sh, not a game it started,
		: and a game left reading the console would eat the next commands
		tmo 300 sh smoke.sh </dev/null >smoke.log 2>&1
		echo "$g smoke $?" >>$R
	fi
	rm -f *.o
	if test $clean = yes
	then
		for f in *
		do
			case $f in
			*.log)	;;
			*)	rm -r $f ;;
			esac
		done
	fi
done
cd $top
df >>$R 2>&1
echo "mkall end" >>$R
