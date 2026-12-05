uses System;
var calls:integer;
function Source:array of integer;begin Inc(calls);Write('S');Result:=Arr(3,1,2);end;
begin
  var a:=Arr(3,1,2);Writeln(a.Min,'|',a.Max);
  Writeln(Source.Min,'|',calls);
  var n:=Double.NaN;var doubles:=Arr(1.0,n,2.0);Writeln(doubles.Min,'|',doubles.Max);Writeln(doubles.Min&<real>,'|',doubles.Max&<real>);
  var singles:=Arr(single(1),single(n));Writeln(singles.Min,'|',singles.Max);
  var strings:=new string[2];strings[0]:=nil;strings[1]:='a';Writeln(strings.Min=nil,'|',strings.Max);
  var bools:=Arr(True,False);Writeln(bools.Min,'|',bools.Max);
  var unsigneds:=Arr(UInt64.MaxValue,UInt64(1));Writeln(unsigneds.Min,'|',unsigneds.Max);
end.