program TupleInstanceEquals;
uses System;
type Pair=(integer,string);OtherPair=(real,string);
begin
 var first:Pair:=(1,'hello');var same:Pair:=(1,'hello');var different:Pair:=(2,'hello');
 Writeln(first.Equals(same),'|',first.Equals(different),'|',first.Equals(nil),'|',first.Equals(1));
 var other:OtherPair:=(1.0,'hello');Writeln(first.Equals(other));
 var equals:Object->boolean:=first.Equals;first:=different;Writeln(equals(same),'|',equals(different));
 var boxed:Object:=same;Writeln(equals(boxed),'|',equals(nil));
 var nested:=((1,'hello'),Double.NaN);var matching:=((1,'hello'),Double.NaN);Writeln(nested.Equals(matching));
end.