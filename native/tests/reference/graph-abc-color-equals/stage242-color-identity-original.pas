uses GraphABC,System.Reflection,System.Collections.Generic;
var writer:=new System.IO.StreamWriter('stage242-color-identity-original.out',false,new System.Text.UTF8Encoding(false));
begin
  foreach var method in typeof(Color).GetMethods(BindingFlags.Public or BindingFlags.Instance or BindingFlags.Static or BindingFlags.DeclaredOnly) do
    if (method.Name='Equals') or (method.Name='GetHashCode') then writer.WriteLine(method.ToString);
  foreach var contract in typeof(Color).GetInterfaces do writer.WriteLine(contract.FullName);
  writer.WriteLine(EqualityComparer&<Color>.Default.GetType.FullName);
  writer.Close;GraphABC.CloseWindow;
end.