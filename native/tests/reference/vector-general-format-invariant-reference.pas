uses System;
begin
 var generator:=new System.Random(7536);var bytes:=new byte[8];
 var invariant:=System.Globalization.CultureInfo.InvariantCulture;
 for var i:=0 to 127 do begin
  generator.NextBytes(bytes);var value:=System.BitConverter.ToDouble(bytes,0);
  foreach var digits in Arr(-MaxInt-1,-1010,-1,0,1,2,6,14,15,16,17,18,99,100,1010,MaxInt) do
   Writeln(System.BitConverter.ToInt64(bytes,0).ToString('X16',invariant),'|',digits,'|',value.ToString('G'+digits,invariant));
 end;
end.
