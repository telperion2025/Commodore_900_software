: gemaes.sh - build the GEM AES for the C900 inside Coherent.
: Run as: sh /f0/gemaes.sh, with the build floppy mounted on /f0.
: It unpacks the shell archives into /aes, compiles every AES module
: with cc -c, links the segld loader (ports/moria900/segld) with the
: libc the modules need, and sets up the GEM tree in /gem: the object
: list, the big-endian GEM.RSC, and an empty DESKTOP.APP for the shell
: to find (the demo application is linked into the AES).
L=/aes/build.log
mkdir /aes
mkdir /gem
cd /aes
for p in /f0/aes*.sh
do
	sh $p
done
echo == gemaes build >$L
echo : aes objects >/gem/aes.lst
for f in c900main c900disp c900dos c900gsx c900lib c900vdi c9demo gemaplib gemasync gembase
do
	echo -- $f >>$L
	cc -c $f.c >err.txt 2>&1
	echo cc $? >>$L
	grep -v nested err.txt >>$L
	echo /aes/$f.o >>/gem/aes.lst
done
for f in gemcicon gemctrl gemdisp gemevlib gemflag gemfmalt gemfmlib gemfslib gemglobe gemgraf
do
	echo -- $f >>$L
	cc -c $f.c >err.txt 2>&1
	echo cc $? >>$L
	grep -v nested err.txt >>$L
	echo /aes/$f.o >>/gem/aes.lst
done
for f in gemgrlib gemgsxif geminit geminput gemmnlib gemobed gemobjop gemoblib gempd gempplib
do
	echo -- $f >>$L
	cc -c $f.c >err.txt 2>&1
	echo cc $? >>$L
	grep -v nested err.txt >>$L
	echo /aes/$f.o >>/gem/aes.lst
done
for f in gemqueue gemrslib gemsclib gemshlib gemsuper gemwmlib gemwrect optimize xstate
do
	echo -- $f >>$L
	cc -c $f.c >err.txt 2>&1
	echo cc $? >>$L
	grep -v nested err.txt >>$L
	echo /aes/$f.o >>/gem/aes.lst
done
echo == segld >>$L
cc segld.c libref.c >err.txt 2>&1
echo cc $? >>$L
cat err.txt >>$L
mv l.out /gem/segld
size /gem/segld >>$L 2>&1
cp /f0/gem.rsc /gem/GEM.RSC
echo >/gem/DESKTOP.APP
ls -l /gem >>$L
sync
echo gemaes built
