uses GraphWPF,GraphABC;
type Paint=GraphABC.Color;
     Checker=record
       function Equals(a,b:integer):boolean;
       begin Result:=a=b;end;
     end;
begin
  var drawing:Color:=GraphABC.RGB(1,2,3);Writeln(Paint.Equals(drawing,drawing));Writeln(drawing.Equals(GraphWPF.RGB(1,2,3)));
  var compare:(object,object)->boolean:=GraphABC.Color.Equals;Writeln(compare(drawing,17));
  begin var Color:Checker;Writeln(Color.Equals(2,2),'|',Color.Equals(2,3));end;
  Writeln(GraphABC.Color.Equals(clRed,clRed));
end.