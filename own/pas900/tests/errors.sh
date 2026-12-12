: errors.sh - pc must reject bad programs with a line number: sh errors.sh PC
PC=${1-pc}
n=0
for t in 'x := ;' 'y := 1;' 'x := true;' 'if x then x := 1;' 'x := 1 +;' 'writeln(z);'
do
	echo "program e; var x: integer; begin $t end." >err.pas
	if $PC -c err.pas >err.out 2>&1
	then echo "FAIL accepted: $t"; n=1
	else
		if grep 'err.pas:1:' err.out >/dev/null
		then echo "ok rejected: `cat err.out`"
		else echo "FAIL no message: $t"; n=1
		fi
	fi
done
rm -f err.pas err.out err.c
exit $n
