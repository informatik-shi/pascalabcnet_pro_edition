uses GraphABC;
begin
  for var i:=0 to 511 do
  begin
    var a:=byte(i*31 mod 256);var r:=byte(i*67 mod 256);
    var g:=byte(i*127 mod 256);var b:=byte(i*193 mod 256);
    var c:=ARGB(a,r,g,b);var opaque:=RGB(r,g,b);
    Writeln(c.ToArgb,'|',c.Name,'|',GetAlpha(c),'|',GetRed(c),'|',GetGreen(c),'|',GetBlue(c),'|',opaque=ARGB(255,r,g,b));
  end;
end.
