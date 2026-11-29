program BigIntegerFormatBoundaries;
var value:BigInteger:=1;
function ChangeValue:string;begin value:=-129;Result:='X8';end;
begin
  Writeln(value.ToString(ChangeValue));
  for var n:=-1024 to 1024 do begin
    var b:=BigInteger(n);
    Writeln(b.ToString('X'),'|',b.ToString('x6'),'|',b.ToString('G6'));
  end;
  var p:=1bi;
  for var n:=0 to 256 do begin
    Writeln(p.ToString('X'),'|',(-p).ToString('X'),'|',(p-1).ToString('X'),'|',(-p-1).ToString('X'));
    p*=2;
  end;
  var f:=NumberFormat('::','_');f.NegativeSign:='minus';
  var b:=new StringBuilder;
  b.AppendFormat(f,'{0:X8}|{1:R5}',128bi,-129bi);Writeln(b.ToString);
  Writeln((-129bi).ToString(f));
  var nilFormat:string:=nil;Writeln((-129bi).ToString(nilFormat,f));
end.