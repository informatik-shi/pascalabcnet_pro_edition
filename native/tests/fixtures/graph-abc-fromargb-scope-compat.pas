uses GraphABC,GraphWPF;
type Paint=GraphABC.Color;
     LocalColor=record
       function FromArgb(n:integer):integer;
       begin Result:=n+1;end;
     end;
begin
  var drawing:Paint:=GraphABC.Color.FromArgb(1,2,3);var media:GraphWPF.Color:=GraphWPF.RGB(1,2,3);
  Writeln(drawing,'|',media);
  var factory:integer->Paint:=Paint.FromArgb;Writeln(factory(3));
  begin var Color:LocalColor;Writeln(Color.FromArgb(2),'|',Paint.FromArgb(4));end;
  Writeln(GraphABC.Color.FromArgb(128,Paint.Red).Name);
end.