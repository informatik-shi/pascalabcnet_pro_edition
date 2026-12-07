uses GraphABC;
begin
  for var i:=0 to 511 do
  begin
    var a:=i*31 mod 256;var r:=(i*67+i div 256) mod 256;var g:=i*127 mod 256;var b:=i*193 mod 256;
    var c:=Color.FromArgb(a,r,g,b);var bits:=c.ToArgb;
    Writeln(c,'|',c.Name,'|',c.GetHashCode,'|',Color.FromArgb(bits).Equals(c),'|',Color.FromArgb(a,Color.FromArgb(r,g,b)).Equals(c));
  end;
end.