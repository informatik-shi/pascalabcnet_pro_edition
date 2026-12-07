uses GraphABC;
type Paint=GraphABC.Color;
begin
  Writeln(Color.FromArgb(-16711165),'|',Color.FromArgb(1,2,3),'|',Color.FromArgb(4,5,6,7));
  Writeln(Paint.FromArgb(128,clRed),'|',GraphABC.Color.FromArgb(255,clRed).Equals(clRed));
  Writeln(Color.FromArgb(0),'|',Color.FromArgb(integer.MinValue),'|',Color.FromArgb(integer.MaxValue));
  var empty:Color;Writeln(Color.FromArgb(0).Equals(empty),'|',Color.FromArgb(255,empty).Equals(RGB(0,0,0)));
  var n:int64:=int64.MaxValue;Writeln(Color.FromArgb(n),'|',Color.FromArgb(byte(1),word(2),shortint(3)));
  Writeln(Color.FromArgb(255,clTransparent),'|',Color.FromArgb(0,clBlue));
end.