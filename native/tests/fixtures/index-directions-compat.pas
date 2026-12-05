program IndexDirectionsReference;
uses System;
begin
  var a:=Arr(3,1,1,4,4,2);var l:=new List<integer>(a);
  Writeln(a.IndexMin,'|',a.LastIndexMin,'|',a.IndexMax,'|',a.LastIndexMax);
  Writeln(l.IndexMin,'|',l.LastIndexMin,'|',l.IndexMax,'|',l.LastIndexMax);
  Writeln(a.LastIndexMin(1),'|',a.LastIndexMax(3),'|',l.LastIndexMin(1),'|',l.LastIndexMax(3));
  Writeln(l.IndexMin(3),'|',l.IndexMax(4));
  var d:=Arr(real.NaN,3.0,real.NaN,-1.0);var dl:=new List<real>(d);
  Writeln(d.LastIndexMin,'|',d.LastIndexMax,'|',dl.IndexMin,'|',dl.LastIndexMax);
  var strings:array of string:=('b','a','a',nil);var sl:=new List<string>(strings);
  Writeln(strings.LastIndexMin,'|',strings.LastIndexMax,'|',sl.LastIndexMin);
  var one:=new List<integer>;one.Add(7);Writeln(one.IndexMin,'|',one.IndexMax,'|',one.LastIndexMin,'|',one.LastIndexMax);
end.