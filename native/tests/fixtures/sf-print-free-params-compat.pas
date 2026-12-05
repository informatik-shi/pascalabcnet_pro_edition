program SFPrintParamsSavedReference;
uses SF,System.Collections.Generic;
type ParamsAction=procedure(params values:array of Object);
begin
  var a:ParamsAction:=SF.Pr;var b:ParamsAction:=SF.Pr;var line:ParamsAction:=SF.Prln;
  a(1,'x');line(2,'end');Writeln(EqualityComparer&<ParamsAction>.Default.Equals(a,b),'|',EqualityComparer&<ParamsAction>.Default.Equals(a,line));
end.