: gemaes.sh - build the GEM AES and Desktop for the C900 inside Coherent.
: Run as sh /f0/gemaes.sh with the build floppy mounted on /f0.
: It unpacks the shell archives, the AES into /aes and the FreeGEM
: Desktop into /desk, compiles every module with cc -c, links the segld
: loader from ports/moria900 with the libc the modules need, and sets
: up the GEM tree in /gem: the object list, the big-endian GEM.RSC,
: DESKTOP.RSC and DESKHI.ICN, DESKTOP.INF, and empty DESKTOP.APP and
: DEMO.APP files for the shell to find, the programs being linked in.
L=/aes/build.log
mkdir /aes
mkdir /gem
mkdir /desk
cd /desk
for p in /f0/desk*.sh
do
	sh $p
done
cd /aes
for p in /f0/aes*.sh
do
	sh $p
done
echo == gemaes build >$L
echo == vaprobe >>$L
cc vaprobe.c >err.txt 2>&1
echo cc $? >>$L
cat err.txt >>$L
./l.out >>$L 2>&1
echo rc $? >>$L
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
cd /desk
echo == desktop >>$L
for f in desk1 deskact deskapp1 deskapp2 deskapp3 deskcds deskdir deskfpd deskfun deskgraf
do
	echo -- $f >>$L
	cc -c $f.c >err.txt 2>&1
	echo cc $? >>$L
	grep -v nested err.txt >>$L
	echo /desk/$f.o >>/gem/aes.lst
done
for f in deskgsx deskinf deskins deskobj deskppd deskpro deskrsrc desksupp desktop desktype
do
	echo -- $f >>$L
	cc -c $f.c >err.txt 2>&1
	echo cc $? >>$L
	grep -v nested err.txt >>$L
	echo /desk/$f.o >>/gem/aes.lst
done
for f in deskwin optimize d9bind d9dos d9lib
do
	echo -- $f >>$L
	cc -c $f.c >err.txt 2>&1
	echo cc $? >>$L
	grep -v nested err.txt >>$L
	echo /desk/$f.o >>/gem/aes.lst
done
size *.o >>$L 2>&1
cd /aes
echo == segld >>$L
cc segld.c libref.c >err.txt 2>&1
echo cc $? >>$L
cat err.txt >>$L
mv l.out /gem/segld
size /gem/segld >>$L 2>&1
cp /f0/gem.rsc /gem/GEM.RSC
cp /f0/desktop.rsc /gem/DESKTOP.RSC
cp /f0/deskhi.icn /gem/DESKHI.ICN
cp /f0/desktop.inf /gem/DESKTOP.INF
mkdir /gem/GEMAPPS
mkdir /gem/GEMAPPS/GEMSYS
cp /f0/desktop.inf /gem/GEMAPPS/GEMSYS/DESKTOP.INF
echo >/gem/DESKTOP.APP
echo >/gem/DEMO.APP
ls -l /gem >>$L
sync
echo gemaes built
