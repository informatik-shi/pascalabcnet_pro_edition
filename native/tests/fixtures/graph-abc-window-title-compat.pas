uses GraphABC;
begin
  Writeln(WindowTitle,'|',WindowCaption);
  SetWindowTitle('Ночной холст');Writeln(WindowTitle,'|',WindowCaption);
  var setter: procedure(s:string) := GraphABC.SetWindowCaption;
  var titleReader: function:string := GraphABC.WindowTitle;
  setter('ABC');Writeln(titleReader(),'|',GraphABC.WindowCaption);
  GraphABC.SetWindowCaption(nil);Writeln('[',WindowTitle,']|[',WindowCaption,']');
  SetWindowTitle('');Writeln('[',WindowTitle,']|[',WindowCaption,']');
  SetWindowCaption('x'+#0+'y');Writeln(WindowTitle.Length,'|',WindowTitle);
  var first := SetWindowTitle;var second := SetWindowCaption;
  Writeln(first.Equals(second));
  SaveWindow('graphabc-title.png');GraphABC.CloseWindow;
end.
