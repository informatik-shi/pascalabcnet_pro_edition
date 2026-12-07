uses GraphABC,GraphWPF;
begin
  var a:=Pnt(1,2);var b:=Pnt(1.5,2.5);
  Writeln(a.GetType.FullName,'|',a.ToString,'|',b.GetType.FullName,'|',b.ToString);
  var drawing: function(x,y:integer):GraphABC.Point:=Pnt;
  var media: function(x,y:real):GraphWPF.Point:=Pnt;
  Writeln(drawing(3,4).ToString,'|',media(3,4).ToString);
  var inferred:=Pnt;Writeln(inferred(3.5,4.5).GetType.FullName);
  var boxed:object:=GraphABC.Pnt(1,2);var other:object:=GraphABC.Pnt(1,2);
  Writeln(boxed.Equals(other),'|',boxed.GetHashCode,'|',boxed.Equals(object(GraphWPF.Pnt(1,2))));
  var keys:=new HashSet<GraphABC.Point>;keys.Add(GraphABC.Pnt(1,2));keys.Add(GraphABC.Pnt(2,1));keys.Add(GraphABC.Pnt(1,2));
  Writeln(keys.Count,'|',keys.Contains(GraphABC.Pnt(1,2)));
  var dictionary:=new Dictionary<GraphABC.Point,integer>;dictionary.Add(GraphABC.Pnt(3,4),17);Writeln(dictionary[GraphABC.Pnt(3,4)]);
end.
