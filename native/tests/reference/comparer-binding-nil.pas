program ComparerBindingNil;
uses System,System.Collections.Generic;
begin
  try var value:EqualityComparer<integer>:=nil;var hash:integer->integer:=value.GetHashCode;Writeln('bound');
  except on e:Exception do Writeln(e.GetType.Name);end;
  try var value:IEqualityComparer<integer>:=nil;var hash:integer->integer:=value.GetHashCode;Writeln('bound');
  except on e:Exception do Writeln(e.GetType.Name);end;
  try var value:IComparer<integer>:=nil;var compare:function(first,second:integer):integer:=value.Compare;Writeln('bound');
  except on e:Exception do Writeln(e.GetType.Name);end;
end.
