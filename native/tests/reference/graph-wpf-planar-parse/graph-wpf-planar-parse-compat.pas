uses GraphWPF;
function Number(v:real):string;
begin
  if real.IsNaN(v) then Result:='NaN'
  else if real.IsPositiveInfinity(v) then Result:='+Infinity'
  else if real.IsNegativeInfinity(v) then Result:='-Infinity'
  else Result:=v.ToString('G17');
end;
begin
  var cases:=Arr&<string>('1,2','1 2',' 1 , 2 ','1e2,-.25','NaN,Infinity','-Infinity,NaN','0,-0','.5,+.25','1.,2.',#9+'1'+#13#10+'2'+#9,'1'+#160+'2','1'+#8232+'2','1'+#0+',2'+#0,'4.94065645841247e-324,1.7976931348623157e308','2.2250738585072014e-308,-1.7976931348623157e308','-1e-999,-0e-1');
  foreach var s in cases do
  begin
    var p:=Point.Parse(s);var v:=Vector.Parse(s);
    Writeln(Number(p.X),'|',Number(p.Y),'|',Number(v.X),'|',Number(v.Y),'|',real.IsNegativeInfinity(1.0/p.Y));
  end;
Window.Close;
end.
