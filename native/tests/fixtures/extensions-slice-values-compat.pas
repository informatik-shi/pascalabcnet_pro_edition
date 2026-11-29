program SliceHelperValuesCompatibility;
uses PABCExtensions;
type
  CorrectBounds=procedure(situation,len:integer;var first,last:integer;step:integer);
  CountBounds=function(situation,len:integer;var first,last:integer;step:integer):integer;
procedure RunHelpers;
begin
  var correct:CorrectBounds:=PABCExtensions.CorrectFromTo;
  var count:CountBounds:=CheckAndCorrectFromToAndCalcCountForSystemSlice;
  var a:=99;var b:=-99;
  correct(3,8,a,b,-2);Writeln(a,'|',b);
  Writeln(count(0,8,a,b,-2),'|',a,'|',b);
  a:=2;b:=3;Writeln(count(3,8,a,b,3),'|',a,'|',b);
end;
begin
  RunHelpers;
  var bounds:=Arr(99,-99);
  PABCExtensions.CorrectFromTo(3,5,bounds[0],bounds[1],1);Writeln(bounds);
  Writeln(CheckAndCorrectFromToAndCalcCountForSystemSlice(3,5,bounds[0],bounds[0],1),'|',bounds[0]);
end.
