uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-pen-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  OracleRow(PenColor.ToString,'|',PenWidth,'|',PenX,'|',PenY,'|',SmoothingIsOn);
  SetPenColor(clFuchsia);OracleRow(PenColor.ToString,'|',PenColor.IsNamedColor,'|',PenColor=clMagenta);
  SetPenColor(ARGB(1,2,3,4));OracleRow(PenColor.ToString,'|',PenColor.IsNamedColor);
  SetPenWidth(16777217);OracleRow(PenWidth);SetPenWidth(-3);OracleRow(PenWidth);SetPenWidth(0);OracleRow(PenWidth);
  MoveTo(integer.MaxValue,integer.MinValue);MoveRel(1,-1);OracleRow(PenX,'|',PenY);
  SetSmoothingOff;OracleRow(SmoothingIsOn);SetSmoothing(true);OracleRow(SmoothingIsOn);
__oracleWriter.Close;GraphABC.CloseWindow;
end.
