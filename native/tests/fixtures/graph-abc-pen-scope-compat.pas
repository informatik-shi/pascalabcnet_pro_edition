uses GraphABC,GraphWPF;
begin
  MoveTo(1,2);MoveRel(3,4);Writeln(GraphABC.PenX,'|',GraphABC.PenY,'|',GraphWPF.Pen.X,'|',GraphWPF.Pen.Y);
  MoveTo(1.5,2.5);MoveRel(3.5,4.5);Writeln(GraphABC.PenX,'|',GraphABC.PenY,'|',GraphWPF.Pen.X,'|',GraphWPF.Pen.Y);
  var drawing:procedure(x,y:integer):=MoveTo;var media:procedure(x,y:real):=MoveTo;
  drawing(7,8);media(9.5,10.5);Writeln(GraphABC.PenX,'|',GraphABC.PenY,'|',GraphWPF.Pen.X,'|',GraphWPF.Pen.Y);
  var inferred:=MoveTo;inferred(11.5,12.5);Writeln(GraphWPF.Pen.X,'|',GraphWPF.Pen.Y);
  GraphABC.CloseWindow;
end.
