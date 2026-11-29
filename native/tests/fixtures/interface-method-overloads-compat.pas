type SumFunction=function(params items:array of integer):integer;
 ICalc=interface
 function Value(n:integer):integer;
 function Value(s:string):integer;
 function Sum(params items:array of integer):integer;
 end;
 Calc=class(ICalc)
 public offset:integer;
 constructor Create(n:integer);begin offset:=n;end;
 function Value(n:integer):integer;begin Result:=offset+n;end;
 function Value(s:string):integer;begin Result:=offset+s.Length;end;
 function Sum(params items:array of integer):integer;begin Result:=offset+items.Sum;end;
 end;
function Escape:integer->integer;
begin var local:ICalc:=new Calc(5);Result:=local.Value;end;
begin
 var instance:=new Calc(3);var target:ICalc:=instance;
 var number:integer->integer:=target.Value;var text:string->integer:=target.Value;
 Writeln(number(4),'|',text('abc'));instance.offset:=10;Writeln(number(4),'|',text('abc'));
 var sumValue:SumFunction:=target.Sum;Writeln(sumValue(1,2,3),'|',sumValue(Arr(4,5)),'|',sumValue());
 var escaped:=Escape();Writeln(escaped(7));
end.