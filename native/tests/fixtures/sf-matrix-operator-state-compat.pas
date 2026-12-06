uses LinearAlgebraML;
var current:Matrix;
function Right:Matrix;begin Write('R');current:=new Matrix(1,1);current[0,0]:=9;Result:=new Matrix(1,1);Result[0,0]:=2;end;
type Holder=class
 public data:Matrix;
 function GetValue:Matrix;begin Write('G');Result:=data;end;
 procedure SetValue(value:Matrix);begin Write('S');data:=value;end;
 property Value:Matrix read GetValue write SetValue;
end;
begin
 current:=new Matrix(1,1);current[0,0]:=1;var old:=current;current+=Right;Writeln('|',current,'|',old,'|',Object(current)=Object(old));
 var wide:int64:=2147483648;var value:=new Matrix(1,1);value[0,0]:=1;old:=value;value*=wide;Writeln(value,'|',old);
 var holderValue:=new Holder;holderValue.data:=new Matrix(1,1);holderValue.data[0,0]:=1;old:=holderValue.data;holderValue.Value*=wide;Writeln('|',holderValue.data,'|',old);
end.
