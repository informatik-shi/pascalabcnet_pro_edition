uses GraphABC;
begin
  var get:()->integer:=clMoneyGreen.ToArgb;var text:()->string:=clMoneyGreen.ToString;
  clMoneyGreen:=clRed;Writeln(get(),'|',text());
  var colors:=Arr(clMoneyGreen,GraphABC.clMoneyGreen);clMoneyGreen:=ARGB(4,5,6,7);
  Writeln(colors[0],'|',colors[1],'|',clMoneyGreen);
  var channelReader:Color->integer:=GetRed;Writeln(channelReader(clMoneyGreen));
end.