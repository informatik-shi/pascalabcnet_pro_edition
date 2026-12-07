uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-pen-values-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  var setColor:procedure(c:Color):=SetPenColor;var getColor:function:Color:=PenColor;
  var setWidth:procedure(width:integer):=SetPenWidth;var getWidth:function:integer:=PenWidth;
  var move:procedure(x,y:integer):=MoveTo;var shift:procedure(x,y:integer):=MoveRel;
  var smooth:procedure(value:boolean):=SetSmoothing;var checkSmooth:function:boolean:=SmoothingIsOn;
  setColor(clRed);var snapshot:=getColor();setColor(clBlue);OracleRow(snapshot.ToString,'|',getColor().ToString);
  setWidth(7);move(10,20);shift(-3,4);smooth(false);OracleRow(getWidth(),'|',PenX,'|',PenY,'|',checkSmooth());
  SetSmoothingOn;OracleRow(checkSmooth());
  SetPenColor(Color.Empty);OracleRow(getColor().IsEmpty,'|',getColor().Equals(Color.Empty));
  SetPenColor(ARGB(0,0,0,0));OracleRow(getColor().IsEmpty,'|',getColor().Equals(ARGB(0,0,0,0)));
__oracleWriter.Close;GraphABC.CloseWindow;
end.
