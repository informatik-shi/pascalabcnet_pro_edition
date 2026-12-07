uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-point-scale-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

var current:=Pnt(3,5);calls:=0;
function Factor:real;
begin calls+=1;current.X:=99;Result:=0.5;end;
function Make:Point;
begin calls+=1;Result:=Pnt(1,3);end;
begin
  OracleRow((Pnt(1,3)*0.5).ToString,'|',(Pnt(-1,-3)*0.5).ToString);
  OracleRow((Pnt(3,5)*0.5).ToString,'|',(Pnt(-3,-5)*0.5).ToString);
  OracleRow((Pnt(7,-9)*2).ToString,'|',(Pnt(7,-9)*Single(0.5)).ToString);
  OracleRow((current*Factor()).ToString,'|',current.ToString,'|',calls);
  OracleRow((Make()*2.0).ToString,'|',calls);
__oracleWriter.Close;GraphABC.CloseWindow;
end.
