uses GraphABC;
var writer:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage248-point-oracle\original.out',false,new System.Text.UTF8Encoding(false));
begin
 foreach var pt in Arr(Pnt(0,0),Pnt(1,2),Pnt(3,4),Pnt(-1,5),Pnt(integer.MinValue,integer.MaxValue)) do
  writer.WriteLine(pt.ToString+'|'+pt.GetHashCode.ToString+'|'+pt.IsEmpty.ToString);
 var pt:=new Point(65538);writer.WriteLine(pt.ToString);pt.X:=7;pt.Y:=9;pt.Offset(-2,3);writer.WriteLine(pt.ToString);
 foreach var contract in typeof(Point).GetInterfaces do writer.WriteLine(contract.FullName);
 writer.Close;CloseWindow;
end.