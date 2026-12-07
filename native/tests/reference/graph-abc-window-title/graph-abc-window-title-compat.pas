uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-window-title-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  OracleRow(WindowTitle,'|',WindowCaption);
  SetWindowTitle('Ночной холст');OracleRow(WindowTitle,'|',WindowCaption);
  var setter: procedure(s:string) := GraphABC.SetWindowCaption;
  var titleReader: function:string := GraphABC.WindowTitle;
  setter('ABC');OracleRow(titleReader(),'|',GraphABC.WindowCaption);
  GraphABC.SetWindowCaption(nil);OracleRow('[',WindowTitle,']|[',WindowCaption,']');
  SetWindowTitle('');OracleRow('[',WindowTitle,']|[',WindowCaption,']');
  SetWindowCaption('x'+#0+'y');OracleRow(WindowTitle.Length,'|',WindowTitle);
  var first := SetWindowTitle;var second := SetWindowCaption;
  OracleRow(first.Equals(second));
  SaveWindow('graphabc-title.png');GraphABC.CloseWindow;
__oracleWriter.Close;GraphABC.CloseWindow;
end.
