program SFPrintFreeStateReference;
uses SF;
type Item=class
  public function ToString:string;override;
  begin PrintDelimDefault:='|';Result:='v';end;
end;
function Pr(x:integer):integer:=x+100;
function Left:integer;begin Write('L');Result:=1;end;
function Right:string;begin Write('R');Result:='x';end;
begin
  Writeln(Pr(2));SF.Pr(Left,Right);Writeln('|');
  var entry:=new Item;SF.Pr(1,entry,3);Writeln;
  PrintDelimDefault:=' ';SF.Prln(1,entry,3);
  PrintDelimDefault:=nil;SF.Prln(1,2);
end.