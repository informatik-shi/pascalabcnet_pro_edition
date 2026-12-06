uses GraphWPF;
function Printable(s:string):string;
begin
  Result:='';
  foreach var c in s do
    if c=#8734 then Result+='Infinity' else Result+=c;
end;
begin
  var p:=Pnt(1.2345678901234567,1.7976931348623157e308);
  var v:=Vect(4.94065645841247e-324,1e-20);
  Writeln(p,'|',v);Writeln(p.ToString,'|',v.ToString);
  var pointText:=Pnt(real.NaN,real.PositiveInfinity).ToString;
  var vectorText:=Vect(-0.0,real.NegativeInfinity).ToString;
  Writeln(Printable(pointText),'|',Printable(vectorText));
  Writeln(p.X=1.2345678901234567,'|',v.Y=1e-20);
Window.Close;
end.
