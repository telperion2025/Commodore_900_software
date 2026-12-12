program Files;
var f: text;
    line: string;
    n, total, k: integer;
begin
  assign(f, 'pasfile.tmp');
  rewrite(f);
  writeln(f, 'first line');
  writeln(f, 10, ' ', 20, ' ', 30);
  write(f, 'last');
  close(f);
  reset(f);
  readln(f, line);
  writeln('[', line, ']');
  total := 0;
  for k := 1 to 3 do begin read(f, n); total := total + n end;
  readln(f);
  writeln(total);
  while not eof(f) do begin
    readln(f, line); writeln('<', line, '>')
  end;
  close(f);
  append(f); writeln(f, '!'); close(f);
  reset(f); n := 0;
  while not eof(f) do begin readln(f, line); n := n + 1 end;
  writeln(n, ' lines');
  readln(n, k);
  writeln(n * k);
  readln(line);
  writeln('[', line, '] ', eof)
end.
