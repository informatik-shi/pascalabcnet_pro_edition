uses LinearAlgebraML,System.Collections.Generic;
begin
  var values:=new Vector(Arr(3,4));
  var sum:()->real:=values.Sum;var average:()->real:=values.Average;
  var dot:Vector->real:=values.Dot;var norm:()->real:=values.Norm;
  var minimum:()->real:=values.Min;var maximum:()->real:=values.Max;
  Writeln(sum(),'|',average(),'|',dot(values),'|',norm(),'|',minimum(),'|',maximum());
  values[0]:=0;Writeln(sum(),'|',average(),'|',dot(values),'|',norm(),'|',minimum(),'|',maximum());
  var again:()->real:=values.Sum;Writeln(sum=again,'|',EqualityComparer&<()->real>.Default.Equals(sum,again));
end.
