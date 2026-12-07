uses GraphABC,GraphWPF;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-fromargb-scope-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type Paint=GraphABC.Color;
     LocalColor=record
       function FromArgb(n:integer):integer;
       begin Result:=n+1;end;
     end;
begin
  var drawing:Paint:=GraphABC.Color.FromArgb(1,2,3);var media:GraphWPF.Color:=GraphWPF.RGB(1,2,3);
  OracleRow(drawing,'|',media);
  var factory:integer->Paint:=Paint.FromArgb;OracleRow(factory(3));
  begin var Color:LocalColor;OracleRow(Color.FromArgb(2),'|',Paint.FromArgb(4));end;
  OracleRow(GraphABC.Color.FromArgb(128,Paint.Red).Name);
__oracleWriter.Close;GraphABC.CloseWindow;
end.
