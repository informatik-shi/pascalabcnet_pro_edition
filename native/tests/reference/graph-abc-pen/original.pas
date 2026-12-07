uses GraphABC;
var writer:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage252-pen-oracle\original.out',false,new System.Text.UTF8Encoding(false));
begin
 writer.WriteLine(PenColor.ToString+'|'+PenWidth.ToString+'|'+PenX.ToString+'|'+PenY.ToString+'|'+SmoothingIsOn.ToString);
 SetPenColor(clFuchsia);writer.WriteLine(PenColor.ToString+'|'+PenColor.IsNamedColor.ToString+'|'+(PenColor=clMagenta).ToString);
 SetPenColor(ARGB(1,2,3,4));writer.WriteLine(PenColor.ToString+'|'+PenColor.IsNamedColor.ToString);
 SetPenWidth(16777217);writer.WriteLine(PenWidth.ToString);SetPenWidth(-3);writer.WriteLine(PenWidth.ToString);SetPenWidth(0);writer.WriteLine(PenWidth.ToString);
 MoveTo(integer.MaxValue,integer.MinValue);MoveRel(1,-1);writer.WriteLine(PenX.ToString+'|'+PenY.ToString);
 SetSmoothingOff;writer.WriteLine(SmoothingIsOn.ToString);SetSmoothing(true);writer.WriteLine(SmoothingIsOn.ToString);
 writer.Close;CloseWindow;
end.