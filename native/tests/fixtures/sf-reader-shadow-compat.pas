program SFReaderShadowReference;
uses SF;
type Worker=class
public
  function RI2:integer:=77;
  function Run:integer:=RI2;
end;

begin
  var workerValue:=new Worker;
  Writeln(workerValue.Run);
  Writeln(SF.RAI(2));Readln;
  var SF:=workerValue;
  Writeln(SF.RI2);
end.