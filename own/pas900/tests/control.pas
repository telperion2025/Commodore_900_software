program Control;
label 99;
type Color = (Red, Green, Blue);
var i, j, n: integer;
    c: Color;
    ch: char;
    s: set of char;
    digits: set of 0..9;
const Greeting = 'hi';
      Big = 100000;
      Limit: integer = 3;
procedure Count(n: integer); forward;
function Fact(n: integer): longint;
begin
  if n <= 1 then Fact := 1 else Fact := n * Fact(n - 1)
end;
procedure Count(n: integer);
begin
  if n > 0 then begin Count(n - 1); write(n) end
end;
function Classify(x: integer): string;
begin
  case x of
    0: Classify := 'zero';
    1, 2, 3: Classify := 'small';
    4..9: Classify := 'medium';
  else
    Classify := 'large'
  end
end;
procedure Outer;
var total: integer;
  procedure Add(k: integer);
    procedure Twice;
    begin total := total + 2 * k end;
  begin Twice end;
begin
  total := 0;
  Add(1); Add(10);
  writeln('total=', total)
end;
begin
  writeln(Fact(10), ' ', Big div 7, ' ', Big mod 7, ' ', -7 mod 3, ' ', -7 div 2);
  Count(5); writeln;
  for i := 0 to 12 do write(Classify(i)[1]); writeln;
  Outer;
  for c := Red to Blue do write(ord(c)); writeln;
  c := succ(Red); if c = Green then writeln('green');
  s := ['a'..'e', 'x'];
  for ch := 'a' to 'z' do if ch in s then write(ch); writeln;
  if 'c' in ['a', 'c'] then writeln('in');
  digits := [1, 3, 5] + [7]; digits := digits - [3];
  for i := 0 to 9 do if i in digits then write(i); writeln;
  i := 0;
  repeat i := i + 1 until i >= 4;
  j := 0;
  while true do begin j := j + 1; if j = 6 then goto 99 end;
99: writeln(i, ' ', j, ' ', Greeting, ' ', Limit);
  n := 0;
  for i := 1 to 3 do for j := i to 3 do inc(n);
  dec(n, 2);
  writeln(n, ' ', odd(n), ' ', not odd(n), ' ', 6 and 3, ' ', 6 or 3, ' ', 6 xor 3, ' ', 1 shl 4, ' ', 256 shr 4);
  for ch := 'z' downto 'w' do write(ch); writeln;
  writeln(ord('A'), chr(66), pred(10), succ('a'), abs(-5), sqr(7), maxint);
  if (1 < 2) and not (3 < 2) or false then writeln('logic ok')
end.
