uses LinearAlgebraML;
procedure Report(f:()->Vector);begin try f();except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;end;
begin
 foreach var locale in Arr('ru','en') do begin
 __CONFIG__['locale']:=locale;
 var one:=new Vector(Arr(1));var two:=new Vector(Arr(1,2));var missing:Vector;
 Report(()->one+two);Report(()->one-two);Report(()->begin one+=two;Result:=one;end);
 Report(()->begin one-=two;Result:=one;end);Report(()->one/0.0);Report(()->missing/0.0);
 Report(()->missing/1.0);Report(()->one+missing);Report(()->missing+1.0);
 Report(()->begin missing*=2;Result:=missing;end);
end;end.
