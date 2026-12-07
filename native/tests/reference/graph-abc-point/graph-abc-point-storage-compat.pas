uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-point-storage-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

var getters:=0;setters:=0;
type Holder=class
  stored:Point:=Pnt(1,2);
  function GetValue:Point;
  begin getters+=1;Result:=stored;end;
  procedure SetValue(p:Point);
  begin setters+=1;stored:=p;end;
  property Value:Point read GetValue write SetValue;
end;
var points:=Arr(Pnt(3,4));
var count:=0;
function Index:integer;
begin Inc(count);Result:=0;end;
function Delta:integer;
begin points:=Arr(Pnt(8,9));Result:=1;end;
procedure Shift(const p:Point);
begin p.Offset(1,2);OracleRow(p.X,'|',p.Y);end;
begin
  points[Index()].Offset(Delta(),2);OracleRow(count,'|',points[0].X,'|',points[0].Y);
  var h:=new Holder;h.Value.Offset(1,2);OracleRow(h.stored.X,'|',h.stored.Y,'|',getters,'|',setters);
  var p:=Pnt(3,4);Shift(p);OracleRow(p.X,'|',p.Y);
__oracleWriter.Close;GraphABC.CloseWindow;
end.
