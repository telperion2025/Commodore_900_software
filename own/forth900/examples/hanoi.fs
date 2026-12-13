\ hanoi.fs - towers of Hanoi, recursion with the data stack
VARIABLE MOVES
: HANOI ( n from to via -- )
   3 PICK 0= IF 2DROP 2DROP EXIT THEN
   >R >R >R 1- R> R> R>          ( n-1 from to via )
   3 PICK 3 PICK 2 PICK 4 PICK   ( .. n-1 from via to )
   RECURSE
   1 MOVES +!
   ROT >R SWAP R> SWAP ROT       ( n-1 via to from )
   RECURSE ;
0 MOVES !  10 1 3 2 HANOI  MOVES @ . ." moves for 10 discs" CR
