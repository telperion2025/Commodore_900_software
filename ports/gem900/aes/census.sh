: census.sh - unpack the AES shell archives from the floppy into /aes on
: the hard disk, compile every file with Coherent cc there and keep each
: result next to it for off-line reading. Run as: sh /f0/census.sh
mkdir /aes
cd /aes
for p in /f0/aes*.sh
do
	sh $p
done
for f in *.c
do
	echo $f
	cc -c $f >$f.log 2>&1
	echo $? >$f.rc
done
ls -l *.o >sizes.txt
size *.o >>sizes.txt 2>&1
cc sjprobe.c >sjprobe.txt 2>&1
./l.out >>sjprobe.txt 2>&1
echo rc $? >>sjprobe.txt
