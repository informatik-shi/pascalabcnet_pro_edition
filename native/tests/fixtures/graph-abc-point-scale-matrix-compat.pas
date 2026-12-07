uses GraphABC;
begin
  for var i:=0 to 511 do
  begin
    var p:=Pnt(i-256,511-i);var factor:=(i mod 9-4)/2.0;
    var result:=p*factor;
    Writeln(result.ToString,'|',result.GetHashCode,'|',p.ToString);
  end;
end.
