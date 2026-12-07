uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-point-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  var p:Point;OracleRow(p.ToString,'|',p.IsEmpty,'|',p.GetHashCode);
  p:=Pnt(3,4);OracleRow(p.ToString,'|',p.X,'|',p.Y,'|',p.IsEmpty,'|',p.GetHashCode);
  var copy:=p;p.X:=7;p.Y:=9;OracleRow(p.ToString,'|',copy.ToString);
  p.Offset(-2,3);OracleRow(p.ToString);p.Offset(Pnt(1,-2));OracleRow(p.ToString);
  var packed:=new Point(65538);OracleRow(packed.ToString);
  var signed:=new Point(-1);OracleRow(signed.ToString);
  var wide:=new Point(integer.MinValue,integer.MaxValue);wide.Offset(-1,1);OracleRow(wide.ToString);
  OracleRow(p.Equals(Pnt(6,10)),'|',p.Equals(nil),'|',p.GetType.FullName);
  var reader:function:string:=p.ToString;var hashReader:function:integer:=p.GetHashCode;
  p.X:=99;OracleRow(reader(),'|',hashReader(),'|',p.ToString);
  var move:procedure(dx,dy:integer):=p.Offset;move(1,2);OracleRow(p.ToString);
  OracleRow(p=copy,'|',p<>copy);
  var factory:function(x,y:integer):Point:=GraphABC.Pnt;OracleRow(factory(8,9).ToString);
  var propertyInfo:=typeof(Point).GetProperty('X');OracleRow(propertyInfo.PropertyType,'|',propertyInfo.CanRead,'|',propertyInfo.CanWrite);
  var names:='';foreach var item in typeof(Point).GetProperties do names+=item.Name+'|';OracleRow(names);
__oracleWriter.Close;GraphABC.CloseWindow;
end.
