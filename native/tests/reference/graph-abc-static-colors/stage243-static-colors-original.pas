uses GraphABC,System.Reflection;
var writer:=new System.IO.StreamWriter('stage243-static-colors-original.out',false,new System.Text.UTF8Encoding(false));
procedure Show(labelText:string;c:Color);
begin writer.WriteLine(labelText+'|'+c.ToArgb+'|'+integer(c.ToKnownColor)+'|'+c.GetHashCode+'|'+c.Name);end;
begin
  foreach var p in typeof(Color).GetProperties(BindingFlags.Public or BindingFlags.Static or BindingFlags.DeclaredOnly) do
    if p.PropertyType=typeof(Color) then Show(p.Name,Color(p.GetValue(nil,nil)));
  foreach var field in typeof(Color).GetFields(BindingFlags.Public or BindingFlags.Static or BindingFlags.DeclaredOnly) do
    if field.FieldType=typeof(Color) then Show(field.Name,Color(field.GetValue(nil)));
  writer.Close;GraphABC.CloseWindow;
end.