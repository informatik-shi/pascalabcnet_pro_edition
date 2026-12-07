uses GraphABC;
procedure Change(var c:Color);
begin c:=clBlue;end;
begin
  Writeln(clMoneyGreen);
  var copy:=clMoneyGreen;var boxed:object:=clMoneyGreen;
  clMoneyGreen:=clRed;Writeln(GraphABC.clMoneyGreen);
  Change(GraphABC.clMoneyGreen);Writeln(clMoneyGreen);
  Writeln(copy);Writeln(boxed);
end.