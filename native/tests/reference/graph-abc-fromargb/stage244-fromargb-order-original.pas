uses GraphABC;
var writer:=new System.IO.StreamWriter('stage244-fromargb-order-original.out',false,new System.Text.UTF8Encoding(false));
function Mark(i:integer):integer;
begin writer.Write(i);Result:=-1;end;
begin
  System.Threading.Thread.CurrentThread.CurrentUICulture:=new System.Globalization.CultureInfo('en-US');
  try var invalid:=Color.FromArgb(Mark(0),Mark(1),Mark(2),Mark(3));except on e:Exception do writer.WriteLine('|'+e.GetType.Name+'|'+e.Message);end;
  writer.Close;GraphABC.CloseWindow;
end.