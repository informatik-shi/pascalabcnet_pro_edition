uses MLUtilsABC,System;
begin
  var before:=Environment.TickCount and MaxInt;var provided:=True;
  var value:=ResolveRandomSeed(-1,provided);var after:=System.Environment.TickCount and MaxInt;
  var inside:boolean;
  if before<=after then inside:=(value>=before) and (value<=after) else inside:=(value>=before) or (value<=after);
  Writeln(inside,'|',provided,'|',TypeToTypeName(value.GetType));
end.
