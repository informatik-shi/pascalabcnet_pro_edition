uses LinearAlgebraML;
type Box = class
 public data:Vector;
 function GetValue:Vector;begin Write('G');Result:=data;end;
 procedure SetValue(v:Vector);begin Write('S');data:=v;end;
 property Value:Vector read GetValue write SetValue;
 property ReadOnlyValue:Vector read GetValue;
end;
function Right:Vector;begin Write('R');Result:=new Vector(Arr(2,3));end;
function Scale:real;begin Write('C');Result:=2;end;
begin
 var b:=new Box;b.data:=new Vector(Arr(1,1));b.Value+=Right;Writeln('|',b.data);
 var old:=b.data;b.Value*=Scale;Writeln('|',b.data,'|',old,'|',Object(b.data)=Object(old));
 b.Value+=1;Writeln('|',b.data);b.Value/=2;Writeln('|',b.data);
end.
