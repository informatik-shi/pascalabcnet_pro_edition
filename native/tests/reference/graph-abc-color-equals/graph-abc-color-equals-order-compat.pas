uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-color-equals-order-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

var current:=clRed;calls:=0;getters:=0;
function Change:object;
begin calls+=1;current:=clBlue;Result:=clBlue;end;
type Holder=class
  function GetValue:Color;
  begin getters+=1;Result:=current;end;
  property Value:Color read GetValue;
end;
procedure CheckCopy(const value:Color);
begin OracleRow(value.Equals(Change()),'|',value);end;
begin
  OracleRow(current.Equals(Change()),'|',current,'|',calls);
  current:=clRed;OracleRow(Color.Equals(current,Change()),'|',current,'|',calls);
  var instance:=new Holder;current:=clRed;OracleRow(instance.Value.Equals(Change()),'|',getters,'|',calls);
  current:=clRed;var saved:object->boolean:=instance.Value.Equals;current:=clBlue;OracleRow(saved(clRed),'|',getters);
  current:=clRed;CheckCopy(current);OracleRow(current,'|',calls);
__oracleWriter.Close;GraphABC.CloseWindow;
end.
