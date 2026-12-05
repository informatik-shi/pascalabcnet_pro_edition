// Development reference generator: compile with the original Framework compiler.
// Argument: single-reference.tsv. Output preserves its first three columns and
// adds independent Framework G7 display text for the retained IEEE binary32 bits.
program SingleFrameworkDisplayReference;
uses System,System.Globalization;
begin
  Console.OutputEncoding:=new System.Text.UTF8Encoding(False);
  Writeln('# Framework binary32 G7 display; IEEE reference bits remain unchanged.');
  foreach var row in ReadAllLines(ParamStr(1)) do
  begin
    if row.StartsWith('#') or (row.Length=0) then continue;
    var columns:=row.Split(#9);
    var bits:=Convert.ToUInt32(columns[2],16);
    var value:=BitConverter.ToSingle(BitConverter.GetBytes(bits),0);
    Writeln(columns[0],#9,columns[1],#9,columns[2],#9,value.ToString('G7',NumberFormatInfo.InvariantInfo));
  end;
end.
