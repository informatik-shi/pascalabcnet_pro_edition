uses GraphABC,GraphWPF;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-static-color-scope-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type Paint=GraphABC.Color;
     LocalColor=record AliceBlue:integer end;
begin
  var drawing:Paint:=Paint.Aqua;OracleRow(drawing,'|',drawing.GetHashCode);
  var media:Color:=GraphWPF.RGB(1,2,3);OracleRow(media,'|',Paint.Empty);
  begin
    var Color:LocalColor;Color.AliceBlue:=17;OracleRow(Color.AliceBlue,'|',GraphABC.Color.AliceBlue);
  end;
__oracleWriter.Close;GraphABC.CloseWindow;
end.
