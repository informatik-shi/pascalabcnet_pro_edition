uses GraphABC;
type Paint=GraphABC.Color;
const red=clRed;
begin
  var c:=clRed;Writeln(c.Equals(clRed),'|',c.Equals(RGB(255,0,0)),'|',c.Equals(nil),'|',c.Equals(17));
  var empty:Color;Writeln(empty.Equals(ARGB(0,0,0,0)),'|',empty.Equals(empty),'|',red.Equals(clRed));
  var saved:object->boolean:=c.Equals;var inferred:=c.Equals;c:=clBlue;
  Writeln(saved(clRed),'|',saved(clBlue),'|',inferred(clRed));
  Writeln(Color.Equals(clBlue,c),'|',GraphABC.Color.Equals(nil,nil),'|',Paint.Equals(clRed,RGB(255,0,0)));
  var compare:(object,object)->boolean:=Paint.Equals;var standard:(object,object)->boolean:=object.Equals;
  Writeln(compare(clBlue,c),'|',compare(clRed,c),'|',compare.Equals(standard));
end.