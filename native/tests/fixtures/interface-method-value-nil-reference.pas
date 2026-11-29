uses System;
type Probe=interface function Add(value:integer):integer;end;
begin
 var comparable:IComparable<integer>;try var method:integer->integer:=comparable.CompareTo;Writeln('comparable|bound');except on e:Exception do Writeln('comparable|',e.GetType.Name);end;
 var equatable:IEquatable<string>;try var method:string->boolean:=equatable.Equals;Writeln('equatable|bound');except on e:Exception do Writeln('equatable|',e.GetType.Name);end;
 var target:Probe;try var method:integer->integer:=target.Add;Writeln('user|bound');except on e:Exception do Writeln('user|',e.GetType.Name);end;
end.