program Strings;
var s, t: string;
    u: string[5];
    i, code: integer;
    c: char;
function Rev(x: string): string;
var i: integer;
begin
  Result := '';
  for i := length(x) downto 1 do Result := Result + x[i]
end;
begin
  s := 'Hello';
  t := s + ', ' + 'world' + '!';
  writeln(t, ' ', length(t));
  u := t;                          { truncated to 5 }
  writeln(u, '|', length(u));
  writeln(copy(t, 8, 5), '|', pos('world', t), '|', pos('xyz', t));
  writeln(upcase(s), ' ', upcase('q'), ' ', Rev('stressed'));
  delete(t, 6, 7);
  writeln(t);
  insert(' there', t, 6);
  writeln(t);
  str(1234:6, s); writeln('[', s, ']');
  str(-42, s); writeln('[', s, ']');
  val('317', i, code); writeln(i + 1, ' ', code);
  val('31x', i, code); writeln(code);
  s := 'abc';
  if s < 'abd' then writeln('lt');
  if s = 'abc' then writeln('eq');
  if 'b' > s then writeln('gt');
  c := s[2]; writeln(c, ord(s[0]));
  s[1] := 'X'; writeln(s);
  s := concat('a', 'b', 'c', 'd'); writeln(s);
  writeln('it''s', #65#66, 'x':3, 'yz':4, '|')
end.
