uses GraphABC,GraphWPF;
var calls:=0;
function Next:integer;
begin calls+=1;Result:=256+calls;end;
begin
  foreach var value in Arr(-1,0,255,256,257,integer.MinValue,integer.MaxValue) do
    Writeln(value,'|',GraphABC.RGB(value,value,value),'|',GraphWPF.RGB(value,value,value));
  Writeln(GraphABC.RGB(-1,256,257),'|',GraphWPF.RGB(-1,256,257));
  Writeln(GraphABC.ARGB(uint64.MaxValue,int64.MinValue,longword.MaxValue,word.MaxValue),'|',
    GraphWPF.ARGB(uint64.MaxValue,int64.MinValue,longword.MaxValue,word.MaxValue));
  Writeln(GraphABC.RedColor(-1),'|',GraphABC.GreenColor(256),'|',GraphABC.BlueColor(257));
  Writeln(GraphABC.RGB(shortint.MinValue,smallint.MinValue,byte.MaxValue));
  var make: function(r,g,b:byte):GraphABC.Color := GraphABC.RGB;
  var value:integer:=257;Writeln(make(value,value,value));
  Writeln(GraphABC.RGB(Next(),Next(),Next()),'|',calls);
end.
