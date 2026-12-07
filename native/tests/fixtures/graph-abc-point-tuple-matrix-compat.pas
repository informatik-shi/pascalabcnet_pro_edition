uses GraphABC;
begin
  for var i:=0 to 511 do
  begin
    var input:=(i*1048577-268435457,268435457-i*65537);
    var p:Point:=input;var output:(integer,integer):=p;
    Writeln(p.ToString,'|',output.Item1,'|',output.Item2,'|',input.Equals(output),'|',object(input)=object(output));
  end;
end.
