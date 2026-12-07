uses GraphABC;
var writer:=new System.IO.StreamWriter('stage245-negative-pixels-original.out',false,new System.Text.UTF8Encoding(false));
procedure Probe(x,y:integer);
begin
  try var c:=GetPixel(x,y);writer.WriteLine(x+'|'+y+'|'+c.ToString+'|'+c.Name+'|'+c.IsEmpty.ToString);
  except on e:Exception do writer.WriteLine(x+'|'+y+'|'+e.GetType.Name+'|'+e.Message.Replace(#13,'').Replace(#10,'|'));end;
end;
begin
  Probe(-1,0);Probe(0,-1);Probe(-1,-1);Probe(-640,0);Probe(-1,480);Probe(640,-1);Probe(0,480);
  writer.Close;GraphABC.CloseWindow;
end.