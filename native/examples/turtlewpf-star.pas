uses TurtleWPF;

begin
  MoveTo(250,220);
  SetWidth(3);
  SetColor(Colors.RoyalBlue);
  Down;
  for var side:=1 to 5 do
  begin
    Forw(130);
    TurnRight(144);
  end;
  Up;
end.
