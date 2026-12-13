\ core.fs - forth900 core battery (self-checking; run: forth -q core.fs)
INCLUDE tester.fs

\ stack
T{ 1 2 SWAP -> 2 1 }T
T{ 1 2 OVER -> 1 2 1 }T
T{ 1 2 3 ROT -> 2 3 1 }T
T{ 1 2 3 -ROT -> 3 1 2 }T
T{ 1 2 NIP -> 2 }T
T{ 1 2 TUCK -> 2 1 2 }T
T{ 0 ?DUP -> 0 }T
T{ 5 ?DUP -> 5 5 }T
T{ 1 2 3 2 PICK -> 1 2 3 1 }T
T{ 1 2 3 4 3 ROLL -> 2 3 4 1 }T
T{ 1 2 3 DEPTH -> 1 2 3 3 }T
T{ 1 2 2DUP -> 1 2 1 2 }T
T{ 1 2 3 4 2SWAP -> 3 4 1 2 }T
T{ 1 2 3 4 2OVER -> 1 2 3 4 1 2 }T
T{ 1 2 3 4 2DROP -> 1 2 }T
T{ 9 >R 1 R@ R> -> 1 9 9 }T

\ arithmetic (16-bit, symmetric division)
T{ 1 2 + -> 3 }T
T{ 0 5 - -> -5 }T
T{ 12 34 * -> 408 }T
T{ 32767 1 + -> -32768 }T
T{ 100 7 /MOD -> 2 14 }T
T{ -7 2 / -> -3 }T
T{ -7 2 MOD -> -1 }T
T{ 17 5 MOD -> 2 }T
T{ 1000 1000 100 */ -> 10000 }T
T{ 20000 3 2 */ -> 30000 }T
T{ 7 3 5 */MOD -> 1 4 }T
T{ 5 NEGATE -> -5 }T
T{ -9 ABS 9 ABS -> 9 9 }T
T{ 3 4 MIN 3 4 MAX -> 3 4 }T
T{ -5 SGN 0 SGN 7 SGN -> -1 0 1 }T
T{ 5 1+ 5 1- 5 2+ 5 2- -> 6 4 7 3 }T
T{ 6 2* -6 2/ -> 12 -3 }T
T{ 1 4 LSHIFT -1 12 RSHIFT -> 16 15 }T
T{ 300 300 UM* -> 24464 1 }T
T{ 24464 1 300 UM/MOD -> 0 300 }T

\ comparison and logic
T{ 3 4 < 4 3 < -> -1 0 }T
T{ 3 4 > 4 3 > -> 0 -1 }T
T{ 3 3 = 3 4 = 3 4 <> -> -1 0 -1 }T
T{ -1 0 U< 0 -1 U< -> 0 -1 }T
T{ 0 0= 5 0= -3 0< 3 0> -> -1 0 -1 -1 }T
T{ 12 10 AND 12 10 OR 12 10 XOR -> 8 14 6 }T
T{ 0 INVERT 5 NOT -> -1 0 }T
T{ 5 1 10 WITHIN 10 1 10 WITHIN -> -1 0 }T
T{ TRUE FALSE -> -1 0 }T

\ memory
VARIABLE V
T{ 42 V ! V @ -> 42 }T
T{ 3 V +! V @ -> 45 }T
T{ 65 V C! V C@ -> 65 }T
CREATE BUF 10 ALLOT
T{ BUF 10 7 FILL BUF 9 + C@ -> 7 }T
T{ BUF 10 ERASE BUF 4 + C@ -> 0 }T
2VARIABLE W
T{ 5 6 W 2! W 2@ -> 5 6 }T
T{ HERE 4 ALLOT HERE SWAP - -> 4 }T
T{ 3 CELLS CELL+ -> 8 }T
CREATE SRC 1 C, 2 C, 3 C, 4 C,
CREATE DST 4 ALLOT
T{ SRC DST 4 CMOVE DST 3 + C@ -> 4 }T
T{ SRC SRC 1+ 3 MOVE SRC 3 + C@ -> 3 }T
T{ 7 CONSTANT SEVEN SEVEN -> 7 }T

\ control flow
: T-IF IF 1 ELSE 2 THEN ;
T{ -1 T-IF 0 T-IF -> 1 2 }T
: T-UNTIL 0 BEGIN 1+ DUP 5 = UNTIL ;
T{ T-UNTIL -> 5 }T
: T-WHILE 0 BEGIN DUP 10 < WHILE 3 + REPEAT ;
T{ T-WHILE -> 12 }T
: T-DO 0 10 0 DO I + LOOP ;
T{ T-DO -> 45 }T
: T-PLOOP 0 10 0 DO I + 3 +LOOP ;
T{ T-PLOOP -> 18 }T
: T-NEG 0 0 10 DO I + -2 +LOOP ;
T{ T-NEG -> 30 }T
: T-QDO 0 SWAP 0 ?DO 1+ LOOP ;
T{ 0 T-QDO 4 T-QDO -> 0 4 }T
: T-J 0 3 0 DO 4 0 DO J + LOOP LOOP ;
T{ T-J -> 12 }T
: T-LEAVE 0 100 0 DO I 7 = IF LEAVE THEN 1+ LOOP ;
T{ T-LEAVE -> 7 }T
: T-EXIT 1 EXIT 2 ;
T{ T-EXIT -> 1 }T
: T-AGAIN 0 BEGIN 1+ DUP 9 > IF EXIT THEN AGAIN ;
T{ T-AGAIN -> 10 }T
: FACT DUP 1 > IF DUP 1- RECURSE * ELSE DROP 1 THEN ;
T{ 7 FACT -> 5040 }T
: FIB DUP 2 < IF EXIT THEN DUP 1- RECURSE SWAP 2 - RECURSE + ;
T{ 20 FIB -> 6765 }T

\ defining words
: CONST CREATE , DOES> @ ;
T{ 99 CONST NN NN -> 99 }T
: ARRAY CREATE CELLS ALLOT DOES> SWAP CELLS + ;
10 ARRAY AR
T{ 5 3 AR ! 3 AR @ -> 5 }T
T{ 1 2 2CONSTANT TWO TWO -> 1 2 }T
: IMM 77 ; IMMEDIATE
: USE-IMM IMM LITERAL ;
T{ USE-IMM -> 77 }T
: COMPILE-DUP POSTPONE DUP ; IMMEDIATE
: TWICE COMPILE-DUP + ;
T{ 21 TWICE -> 42 }T
T{ ' DUP >BODY ' DUP 4 + = -> -1 }T
T{ 3 ' DUP EXECUTE -> 3 3 }T
: XT-OF ['] SWAP ;
T{ 1 2 XT-OF EXECUTE -> 2 1 }T
T{ CHAR A -> 65 }T
: CA [CHAR] z ;
T{ CA -> 122 }T

\ numbers and BASE
T{ HEX FF DECIMAL -> 255 }T
T{ $10 #10 %10 -> 16 10 2 }T
T{ 'x' -> 120 }T
T{ 2 BASE ! 1010 DECIMAL -> 10 }T
T{ 0 0 S" 123" >NUMBER NIP -> 123 0 0 }T

\ strings
: SQ S" hello" ;
T{ SQ NIP -> 5 }T
T{ SQ DROP C@ -> 104 }T
T{ S" 2 3 +" EVALUATE -> 5 }T
T{ BL WORD abc COUNT NIP -> 3 }T

\ forget
: GONE 1 ;
FORGET GONE
T{ BL WORD GONE FIND NIP -> 0 }T

REPORT
BYE
