uses GraphABC,GraphWPF;
begin
  for var i:=0 to 511 do
  begin
    var a:=i*31-257;var r:=i*67-1025;var g:=i*127+256;var b:=i*193-4097;
    var drawing:=GraphABC.ARGB(a,r,g,b);var media:=GraphWPF.ARGB(a,r,g,b);
    Writeln(drawing.ToArgb,'|',drawing.Name,'|',media);
  end;
end.
