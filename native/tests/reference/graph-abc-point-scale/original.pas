uses GraphABC;
var writer:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage251-point-scale-oracle\original.out',false,new System.Text.UTF8Encoding(false));
procedure Probe(p:Point;r:real);
begin try writer.WriteLine((p*r).ToString);except on e:Exception do writer.WriteLine(e.GetType.Name+'|'+e.Message);end;end;
begin
 Probe(Pnt(1,3),0.5);Probe(Pnt(-1,-3),0.5);Probe(Pnt(3,5),0.5);Probe(Pnt(-3,-5),0.5);
 Probe(Pnt(integer.MaxValue,integer.MinValue),2);Probe(Pnt(1,-1),real.NaN);Probe(Pnt(1,-1),real.PositiveInfinity);Probe(Pnt(0,0),real.PositiveInfinity);
 writer.Close;CloseWindow;
end.