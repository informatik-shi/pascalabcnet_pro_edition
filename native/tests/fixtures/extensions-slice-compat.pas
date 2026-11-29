program SliceHelpersCompatibility;
uses PABCExtensions;
procedure ShowCase(situation,len,leftBound,rightBound,step:integer);
begin
  var a:=leftBound;var b:=rightBound;
  CorrectFromTo(situation,len,a,b,step);
  Write(a,':',b,'|');
  a:=leftBound;b:=rightBound;
  var count:=CheckAndCorrectFromToAndCalcCountForSystemSlice(situation,len,a,b,step);
  Writeln(a,':',b,':',count);
end;
begin
  foreach var direction in Arr(1,2,-1,-3) do
    for var situation:=0 to 4 do ShowCase(situation,8,2,6,direction);
  ShowCase(3,0,100,-100,1);ShowCase(3,0,100,-100,-1);
  ShowCase(3,integer.MinValue,1,2,-1);
  ShowCase(4,0,integer.MinValue,integer.MaxValue,1);
  ShowCase(4,0,integer.MaxValue,integer.MinValue,-1);
  ShowCase(3,8,2,6,integer.MinValue);
  var same:=5;
  CorrectFromTo(3,8,same,same,1);Writeln(same);
  same:=5;
  Writeln(CheckAndCorrectFromToAndCalcCountForSystemSlice(3,8,same,same,-1),'|',same);
  var a:=7;var b:=9;CorrectFromTo(3,8,a,b,0);Writeln(a,'|',b);
end.
