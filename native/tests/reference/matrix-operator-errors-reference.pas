uses LinearAlgebraML;
procedure Check(f:()->Matrix);begin try f();except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;end;
procedure CheckVector(f:()->Vector);begin try f();except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;end;
begin
 var a:=new Matrix(2,2);var b:=new Matrix(1,2);var c:=new Matrix(1,3);var vectorValue:=new Vector(3);
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;Check(()->a+b);Check(()->a-b);Check(()->a*c);CheckVector(()->a*vectorValue);
 end;
 Check(()->a*nil);
end.
