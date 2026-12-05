uses LinearAlgebraML;
type Box = class
 public data:Vector;
 function GetValue:Vector;begin Write('G');Result:=data;end;
 procedure SetValue(v:Vector);begin Write('S');data:=v;end;
 property Value:Vector read GetValue write SetValue;
end;
var current:Box;values:array of Vector;
function Receiver:Box;begin Write('B');Result:=current;end;
function Index:integer;begin Write('I');Result:=0;end;
function Right:Vector;begin Write('R');current.data:=new Vector(Arr(9,9));values[0]:=current.data;Result:=new Vector(Arr(2,3));end;
begin
 values:=new Vector[1];current:=new Box;current.data:=new Vector(Arr(1,1));var old:=current.data;Receiver.Value+=Right;Writeln('|',current.data,'|',old);
 current.data:=new Vector(Arr(1,1));old:=current.data;Receiver.data+=Right;Writeln('|',current.data,'|',old);
 values:=Arr(new Vector(Arr(1,1)));old:=values[0];values[Index]+=Right;Writeln('|',values[0],'|',old);
end.
