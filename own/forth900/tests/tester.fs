\ tester.fs - a small self-checking harness for forth900
\   T{ code -> expected values }T
VARIABLE D0  VARIABLE D1  VARIABLE BAD  VARIABLE #T  VARIABLE #F
CREATE ACTS 32 CELLS ALLOT
: T{  DEPTH D0 ! ;
: ->  DEPTH D0 @ - 0 MAX DUP D1 !  0 ?DO ACTS I CELLS + ! LOOP  DEPTH D0 ! ;
: }T  1 #T +!  0 BAD !
   DEPTH D0 @ - D1 @ = IF
     D1 @ 0 ?DO ACTS I CELLS + @ <> IF -1 BAD ! THEN LOOP
   ELSE -1 BAD !  DEPTH D0 @ - 0 MAX 0 ?DO DROP LOOP THEN
   BAD @ IF 1 #F +! ." FAIL: " TIB #TIB @ TYPE CR THEN ;
: REPORT  #T @ . ." tests, " #F @ . ." failures" CR ;
