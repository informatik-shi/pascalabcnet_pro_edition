uses System;
begin
 var value:IComparable:=IComparable(Object(1));Writeln(value.CompareTo(Object(2)));
end.