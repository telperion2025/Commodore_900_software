: run.sh - start the GEM AES through segld. Run as: sh /f0/run.sh
SEGLD=/gem/segld
export SEGLD
/gem/segld -v /gem/aes.lst >/aes/run.log 2>&1
echo rc $? >>/aes/run.log
sync
