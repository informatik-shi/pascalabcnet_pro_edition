uses GraphABC;
begin
  for var i:=0 to 511 do
  begin
    var packed:=i*1048577-268435457;var p:=new Point(packed);
    Writeln(p.X,'|',p.Y,'|',p.ToString,'|',p.GetHashCode,'|',p.IsEmpty);
  end;
end.
