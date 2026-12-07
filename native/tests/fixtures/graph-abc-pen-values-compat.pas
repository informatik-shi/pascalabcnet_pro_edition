uses GraphABC;
begin
  var setColor:procedure(c:Color):=SetPenColor;var getColor:function:Color:=PenColor;
  var setWidth:procedure(width:integer):=SetPenWidth;var getWidth:function:integer:=PenWidth;
  var move:procedure(x,y:integer):=MoveTo;var shift:procedure(x,y:integer):=MoveRel;
  var smooth:procedure(value:boolean):=SetSmoothing;var checkSmooth:function:boolean:=SmoothingIsOn;
  setColor(clRed);var snapshot:=getColor();setColor(clBlue);Writeln(snapshot.ToString,'|',getColor().ToString);
  setWidth(7);move(10,20);shift(-3,4);smooth(false);Writeln(getWidth(),'|',PenX,'|',PenY,'|',checkSmooth());
  SetSmoothingOn;Writeln(checkSmooth());
  SetPenColor(Color.Empty);Writeln(getColor().IsEmpty,'|',getColor().Equals(Color.Empty));
  SetPenColor(ARGB(0,0,0,0));Writeln(getColor().IsEmpty,'|',getColor().Equals(ARGB(0,0,0,0)));
end.
