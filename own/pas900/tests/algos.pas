program Algos;
{ eight queens, quicksort, a binary tree and string recursion }
const N = 8;
type
  Vec = array[1..20] of integer;
  PTree = ^TreeNode;
  TreeNode = record
    key: string[12];
    count: integer;
    left, right: PTree
  end;
var
  col: array[1..N] of integer;
  solutions: integer;
  v: Vec;
  i: integer;
  root: PTree;
  words: string;
  w: string[12];

function Safe(r, c: integer): boolean;
var k: integer;
begin
  Safe := true;
  for k := 1 to r - 1 do
    if (col[k] = c) or (abs(col[k] - c) = r - k) then Safe := false
end;

procedure Place(r: integer);
var c: integer;
begin
  if r > N then solutions := solutions + 1
  else
    for c := 1 to N do
      if Safe(r, c) then begin col[r] := c; Place(r + 1) end
end;

procedure QSort(var a: Vec; lo, hi: integer);
var i, j, p, t: integer;
begin
  i := lo; j := hi; p := a[(lo + hi) div 2];
  repeat
    while a[i] < p do i := i + 1;
    while a[j] > p do j := j - 1;
    if i <= j then begin
      t := a[i]; a[i] := a[j]; a[j] := t; i := i + 1; j := j - 1
    end
  until i > j;
  if lo < j then QSort(a, lo, j);
  if i < hi then QSort(a, i, hi)
end;

procedure Insert(var t: PTree; k: string);
begin
  if t = nil then begin
    new(t); t^.key := k; t^.count := 1; t^.left := nil; t^.right := nil
  end else if k < t^.key then Insert(t^.left, k)
  else if k > t^.key then Insert(t^.right, k)
  else t^.count := t^.count + 1
end;

procedure Walk(t: PTree);
begin
  if t <> nil then begin
    Walk(t^.left); write(t^.key, ':', t^.count, ' '); Walk(t^.right)
  end
end;

function Pal(s: string): boolean;
begin
  if length(s) <= 1 then Pal := true
  else Pal := (s[1] = s[length(s)]) and Pal(copy(s, 2, length(s) - 2))
end;

function Gcd(a, b: longint): longint;
begin
  if b = 0 then Gcd := a else Gcd := Gcd(b, a mod b)
end;

begin
  solutions := 0;
  Place(1);
  writeln(solutions, ' solutions');
  for i := 1 to 20 do v[i] := (i * 37) mod 23;
  QSort(v, 1, 20);
  for i := 1 to 20 do write(v[i], ' ');
  writeln;
  root := nil;
  words := 'the cat and the dog and the bird ';
  w := '';
  for i := 1 to length(words) do
    if words[i] = ' ' then begin
      if w <> '' then Insert(root, w); w := ''
    end else w := w + words[i];
  Walk(root); writeln;
  writeln(Pal('racecar'), ' ', Pal('pascal'));
  writeln(Gcd(1071, 462), ' ', Gcd(100000, 75000))
end.
