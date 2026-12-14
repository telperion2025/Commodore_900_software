\ io.fs - output formatting; compared with io.exp
1 2 + . CR
-5 . 32767 . -32768 . CR
-1 U. 65535 U. CR
42 6 .R 42 6 U.R CR
HEX FF . 10 . DECIMAL CR
: T ." YES" ; T CR
.( immediate text) CR
65 EMIT 66 EMIT SPACE 67 EMIT 3 SPACES 68 EMIT CR
S" typed" TYPE CR
1 2 3 .S CR DROP DROP DROP
<# 1234 0 # # #S #> TYPE CR
-77 DUP ABS 0 <# #S ROT SIGN #> TYPE CR
: STARS 0 DO 42 EMIT LOOP ; 5 STARS CR
: ERR1 1 ABORT" custom abort" ; ERR1
NOSUCHWORD
1 0 /
DROP DROP
: HALF 1 2 ; HALF . . CR
' DUP .NAME CR
BYE
