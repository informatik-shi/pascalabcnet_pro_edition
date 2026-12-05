program SFCombinatoricsEvaluationReference;
uses SF,System;
function Source:sequence of integer;begin Write('S');Result:=nil;end;
function Width:integer;begin Write('W');Result:=2;end;
function Outer:array of integer;begin Write('A');Result:=Arr(1,2);end;
function Inner:array of integer;begin Write('B');Result:=Arr(10,20);end;
function Callback:(integer,integer)->integer;begin Write('F');Result:=(x,y)->x+y;end;
begin
  try var q:=Source.Prm(Width);except on e:Exception do Writeln('|',e.GetType.Name);end;
  var cartesian:=Outer.Cart(Inner,Callback);Writeln('|created');Writeln(cartesian.JtS(','));
end.