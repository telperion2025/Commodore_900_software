\ sieve.fs - primes below 1000, the classic benchmark shape
1000 CONSTANT N
CREATE FLAGS N ALLOT
: SIEVE  FLAGS N 1 FILL  0
   N 2 DO  FLAGS I + C@ IF
       1+  I N I / < IF  N I DUP * DO 0 FLAGS I + C! J +LOOP THEN
     THEN LOOP ;
SIEVE . ." primes below 1000" CR
