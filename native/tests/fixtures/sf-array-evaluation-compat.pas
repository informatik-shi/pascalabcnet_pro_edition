program SFArrayEvaluationReference;
uses SF;
var calls:integer;
function Size:integer;
begin Inc(calls);Result:=2;end;
begin
  var reader:=SF.RAI;
  var first:=reader(Size);Writeln(first,'|',calls,'|',ReadLexem);Readln;
  var second:=SF.RAR(Size);Writeln(second,'|',calls,'|',ReadLexem);Readln;
  Writeln(SF.RAI(0),'|',ReadLexem);Readln;
  var third:=reader(1);Writeln(third,'|',first);Readln;
end.