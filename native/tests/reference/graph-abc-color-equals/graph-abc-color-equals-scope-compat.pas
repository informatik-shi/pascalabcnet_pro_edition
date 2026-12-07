uses GraphWPF,GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-color-equals-scope-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type Paint=GraphABC.Color;
     Checker=record
       function Equals(a,b:integer):boolean;
       begin Result:=a=b;end;
     end;
begin
  var drawing:Color:=GraphABC.RGB(1,2,3);OracleRow(Paint.Equals(drawing,drawing));OracleRow(drawing.Equals(GraphWPF.RGB(1,2,3)));
  var compare:(object,object)->boolean:=GraphABC.Color.Equals;OracleRow(compare(drawing,17));
  begin var Color:Checker;OracleRow(Color.Equals(2,2),'|',Color.Equals(2,3));end;
  OracleRow(GraphABC.Color.Equals(clRed,clRed));
__oracleWriter.Close;GraphABC.CloseWindow;
end.
