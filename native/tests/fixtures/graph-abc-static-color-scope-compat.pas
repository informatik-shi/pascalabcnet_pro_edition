uses GraphABC,GraphWPF;
type Paint=GraphABC.Color;
     LocalColor=record AliceBlue:integer end;
begin
  var drawing:Paint:=Paint.Aqua;Writeln(drawing,'|',drawing.GetHashCode);
  var media:Color:=GraphWPF.RGB(1,2,3);Writeln(media,'|',Paint.Empty);
  begin
    var Color:LocalColor;Color.AliceBlue:=17;Writeln(Color.AliceBlue,'|',GraphABC.Color.AliceBlue);
  end;
end.