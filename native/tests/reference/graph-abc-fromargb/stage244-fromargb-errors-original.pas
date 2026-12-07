uses GraphABC;
var writer:=new System.IO.StreamWriter('stage244-fromargb-errors-original.out',false,new System.Text.UTF8Encoding(false));
begin
 foreach var culture in Arr('en-US','ru-RU') do
 begin
  System.Threading.Thread.CurrentThread.CurrentUICulture:=new System.Globalization.CultureInfo(culture);
  try var invalid:=Color.FromArgb(-1,2,3);except on e:Exception do writer.WriteLine(culture+'|0|'+e.GetType.Name+'|'+e.Message);end;
  try var invalid:=Color.FromArgb(1,-1,3);except on e:Exception do writer.WriteLine(culture+'|1|'+e.GetType.Name+'|'+e.Message);end;
  try var invalid:=Color.FromArgb(1,2,-1);except on e:Exception do writer.WriteLine(culture+'|2|'+e.GetType.Name+'|'+e.Message);end;
  try var invalid:=Color.FromArgb(-1,1,2,3);except on e:Exception do writer.WriteLine(culture+'|3|'+e.GetType.Name+'|'+e.Message);end;
  try var invalid:=Color.FromArgb(256,clRed);except on e:Exception do writer.WriteLine(culture+'|4|'+e.GetType.Name+'|'+e.Message);end;
  try var invalid:=Color.FromArgb(1,256,2,3);except on e:Exception do writer.WriteLine(culture+'|5|'+e.GetType.Name+'|'+e.Message);end;
  try var invalid:=Color.FromArgb(1,2,256,3);except on e:Exception do writer.WriteLine(culture+'|6|'+e.GetType.Name+'|'+e.Message);end;
  try var invalid:=Color.FromArgb(1,2,3,256);except on e:Exception do writer.WriteLine(culture+'|7|'+e.GetType.Name+'|'+e.Message);end;
  try var invalid:=Color.FromArgb(int64.MaxValue,0,0);except on e:Exception do writer.WriteLine(culture+'|8|'+e.GetType.Name+'|'+e.Message);end;
 end;
 writer.Close;GraphABC.CloseWindow;
end.
