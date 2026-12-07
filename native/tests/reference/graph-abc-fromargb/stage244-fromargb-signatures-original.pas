uses GraphABC,System.Reflection;
var writer:=new System.IO.StreamWriter('stage244-fromargb-signatures-original.out',false,new System.Text.UTF8Encoding(false));
begin
  foreach var method in typeof(Color).GetMethods(BindingFlags.Public or BindingFlags.Static or BindingFlags.DeclaredOnly) do
    if method.Name='FromArgb' then
    begin
      foreach var p in method.GetParameters do writer.Write(p.Name+' ');
      writer.WriteLine;
    end;
  var inferred:=Color.FromArgb;writer.WriteLine(inferred(1));
  var n:int64:=int64.MaxValue;writer.WriteLine(Color.FromArgb(n));
  try var invalid:=Color.FromArgb(n,0,0);except on e:Exception do writer.WriteLine(e.GetType.Name+'|'+e.Message);end;
  writer.Close;GraphABC.CloseWindow;
end.