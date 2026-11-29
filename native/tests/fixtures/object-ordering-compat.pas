program ObjectOrdering;
uses System,System.Collections.Generic;
type E=(A,B,C);
procedure Report(first,second:Object);begin Writeln(Comparer&<Object>.Default.Compare(first,second));end;
begin
  Report(1,2);Report(shortint(-128),shortint(127));Report('a','c');Report('first','second');
  Report(StrToReal('NaN'),0.0);Report(Single.Parse('NaN'),Single.Parse('NaN'));Report(123bi,456bi);
  Report(E.A,E.C);Report(decimal.Parse('1.0'),decimal.Parse('2.0'));
  Report(new DateTime(2020,1,1),new DateTime(2021,1,1));
  Report(nil,1);Report(1,nil);Report(nil,nil);
  var values:=Arr(1,2);Report(values,values);Report(typeof(integer),typeof(integer));
  var numbers:=new List<Object>(Arr&<Object>(3,1,2,1));numbers.Sort;Writeln(numbers.JoinToString(','));
  var ordered:=new SortedSet<Object>(Arr&<Object>(3,1,2,1));Writeln(ordered.JoinToString(','));
  var dictionary:=new SortedDictionary<Object,string>;dictionary.Add(3,'three');dictionary.Add(1,'one');dictionary.Add(2,'two');Writeln(dictionary.Keys.JoinToString(','));
end.
