uses LinearAlgebraML;
var target:Matrix;
function Pick(i:integer):integer;
begin
 Write(i);target[0,0]+=10;Result:=i;
end;
begin
 target:=new Matrix(2,1);target[0,0]:=1;target[1,0]:=2;
 var indices:=Seq(1,0).Select(Pick);
 var result:=target.TakeRows(indices);Writeln('|',target,'|',result);
 target[0,0]:=3;Writeln(target.TakeRows(indices),'|',target);
 var empty:=new Matrix(0,1);
 try empty.TakeRows(indices);except on e:Exception do Writeln('|',e.GetType.Name,'|',e.Message);end;
end.
