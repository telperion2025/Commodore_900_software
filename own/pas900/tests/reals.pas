program Reals;
var x, y: real;
    i: integer;
begin
  x := 2.5; y := x * 4 + 1;
  writeln(y:0:2, ' ', x / 2:6:3, ' ', 7 / 2:0:1);
  writeln(sqrt(16.0):0:1, ' ', trunc(3.7), ' ', round(3.5), ' ', round(-2.5));
  writeln(sin(0):0:3, ' ', cos(0):0:3, ' ', exp(1):0:4, ' ', ln(exp(2)):0:2);
  writeln(arctan(1) * 4:0:5, ' ', abs(-1.5):0:2, ' ', sqr(1.5):0:2);
  i := 3; x := i; writeln(x:0:1, ' ', frac(2.75):0:2, ' ', int(2.75):0:1);
  writeln(1.0e3:0:0, ' ', 12.5e-1:0:2);
  if x > 2.9 then writeln('greater')
end.
