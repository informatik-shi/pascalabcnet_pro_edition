uses GraphABC,GraphWPF;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-pen-scope-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  MoveTo(1,2);MoveRel(3,4);OracleRow(GraphABC.PenX,'|',GraphABC.PenY,'|',GraphWPF.Pen.X,'|',GraphWPF.Pen.Y);
  MoveTo(1.5,2.5);MoveRel(3.5,4.5);OracleRow(GraphABC.PenX,'|',GraphABC.PenY,'|',GraphWPF.Pen.X,'|',GraphWPF.Pen.Y);
  var drawing:procedure(x,y:integer):=MoveTo;var media:procedure(x,y:real):=MoveTo;
  drawing(7,8);media(9.5,10.5);OracleRow(GraphABC.PenX,'|',GraphABC.PenY,'|',GraphWPF.Pen.X,'|',GraphWPF.Pen.Y);
  var inferred:=MoveTo;inferred(11.5,12.5);OracleRow(GraphWPF.Pen.X,'|',GraphWPF.Pen.Y);
  GraphABC.CloseWindow;
__oracleWriter.Close;GraphABC.CloseWindow;
end.
