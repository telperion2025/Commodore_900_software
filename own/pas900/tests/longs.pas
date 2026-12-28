program longs;
{ longint and integer values where the other size is expected: on the C900
  they do not take the same room as a parameter }
const
  neg = -5;
  big = 100000;
var
  l, m: longint;
  w: word;
  i, n: integer;
  code: longint;
  s, t: string;
  c: set of byte;
  r: real;

procedure show(a: integer; b: longint; d: integer);
begin
  writeln(a, ' ', b, ' ', d)
end;

function twice(x: integer): integer;
begin
  if x + 1 in [2, 4, 6] then twice := 2 * x else twice := -x
end;

begin
  l := 4096;
  m := 4;
  w := 1000;
  i := 3;
  writeln(l shr 4, ' ', l shr m, ' ', w shr 3, ' ', l shl 2, ' ', l shl m);
  writeln(i shl m, ' ', 1024 shr i);
  s := 'abcdefgh';
  writeln(copy(s, m, 2), ' ', copy(s, 2, m), ' ', copy(s, big div 50000, 3));
  t := s;
  delete(t, m, 2);
  writeln(t);
  insert('xy', t, m);
  writeln(t);
  writeln(i:m, '|', l:m + 2, '|', s:m * 3, '|');
  r := 2.5;
  writeln(r:m * 2:m - 2);
  str(i:m, t);
  writeln(t, '|');
  show(l div 1024, 5, big div 50000);
  show(big div 50000, big div 50000, -32768);
  show(i - neg, neg, sqr(200) div 100);
  c := [m, l div 512..10];
  for i := 0 to 11 do if i in c then write(i, ' ');
  writeln;
  val('123', n, code);
  writeln(n, ' ', code);
  val('12x', l, code);
  writeln(code);
  n := random(1);
  show(random(1), random(1), random(1) + 7);
  writeln(copy(s, random(1) + 2, 2), ' ', random(1) mod 3);
  i := 2;
  { a function that uses in itself, and in inside in }
  writeln(i * 3 in [twice(3), 9], ' ', i + 1 in [ord(i * 2 in [4]), 3]);
  writeln(paramstr(m) = '')
end.
