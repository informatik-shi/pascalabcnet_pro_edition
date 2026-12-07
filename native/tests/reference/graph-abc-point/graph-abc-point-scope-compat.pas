uses GraphABC,GraphWPF;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-point-scope-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  var a:=Pnt(1,2);var b:=Pnt(1.5,2.5);
  OracleRow(a.GetType.FullName,'|',a.ToString,'|',b.GetType.FullName,'|',b.ToString);
  var drawing: function(x,y:integer):GraphABC.Point:=Pnt;
  var media: function(x,y:real):GraphWPF.Point:=Pnt;
  OracleRow(drawing(3,4).ToString,'|',media(3,4).ToString);
  var inferred:=Pnt;OracleRow(inferred(3.5,4.5).GetType.FullName);
  var boxed:object:=GraphABC.Pnt(1,2);var other:object:=GraphABC.Pnt(1,2);
  OracleRow(boxed.Equals(other),'|',boxed.GetHashCode,'|',boxed.Equals(object(GraphWPF.Pnt(1,2))));
  var keys:=new HashSet<GraphABC.Point>;keys.Add(GraphABC.Pnt(1,2));keys.Add(GraphABC.Pnt(2,1));keys.Add(GraphABC.Pnt(1,2));
  OracleRow(keys.Count,'|',keys.Contains(GraphABC.Pnt(1,2)));
  var dictionary:=new Dictionary<GraphABC.Point,integer>;dictionary.Add(GraphABC.Pnt(3,4),17);OracleRow(dictionary[GraphABC.Pnt(3,4)]);
__oracleWriter.Close;GraphABC.CloseWindow;
end.
