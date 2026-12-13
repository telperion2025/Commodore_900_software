program Records;
type
  PNode = ^Node;
  Node = record
    val: integer;
    next: PNode
  end;
  Point = record x, y: integer end;
  Shape = record
    name: string[10];
    case kind: integer of
      1: (r: integer);
      2: (w, h: integer)
  end;
var head, p: PNode;
    i, sum: integer;
    a, b: Point;
    sh: Shape;
    pts: array[1..3] of Point;
function MkPoint(x, y: integer): Point;
begin
  MkPoint.x := x;
  Result.y := y
end;
procedure Swap(var p: Point);
var t: integer;
begin
  t := p.x; p.x := p.y; p.y := t
end;
begin
  head := nil;
  for i := 1 to 5 do begin
    new(p); p^.val := i * i; p^.next := head; head := p
  end;
  sum := 0; p := head;
  while p <> nil do begin
    sum := sum + p^.val; write(p^.val, ' '); p := p^.next
  end;
  writeln('sum=', sum);
  while head <> nil do begin p := head; head := head^.next; dispose(p) end;
  a := MkPoint(3, 4);
  b := a; Swap(b);
  writeln(a.x, ',', a.y, ' ', b.x, ',', b.y);
  with sh do begin name := 'box'; kind := 2; w := 6; h := 7 end;
  writeln(sh.name, ' ', sh.w * sh.h);
  for i := 1 to 3 do with pts[i] do begin x := i; y := -i end;
  writeln(pts[2].x, pts[3].y);
  if head = nil then writeln('empty')
end.
