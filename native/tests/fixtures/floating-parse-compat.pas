program FloatingParse;
uses System;
type SmallFloat=single;WideFloat=real;SmallTry=function(text:string;var value:single):boolean;WideTry=function(text:string;var value:real):boolean;
begin
  foreach var text in Arr('1,234.5','NaN',NumberFormatInfo.CurrentInfo.PositiveInfinitySymbol,NumberFormatInfo.CurrentInfo.NegativeInfinitySymbol,'-0','1e-9999') do
    Writeln(Single.Parse(text).ToString('R'),'|',Double.Parse(text).ToString('R'));
  foreach var text in Arr('bad','1e9999','Infinity','NaN'+ChrUnicode(0),ChrUnicode(160)+'NaN'+ChrUnicode(160),'1,234.5') do begin
    var small:single:=9;var wide:real:=9;
    Writeln(System.Single.TryParse(text,small),'|',small.ToString('R'),'|',System.Double.TryParse(text,wide),'|',wide.ToString('R'));
  end;
  var absent:string:=nil;var small:single:=9;var wide:real:=9;
  Writeln(Single.TryParse(absent,small),'|',small,'|',Double.TryParse(absent,wide),'|',wide);
  Writeln(SmallFloat.Parse('2.5').ToString('R'),'|',WideFloat.Parse('2.5').ToString('R'),'|',real.Parse('2.5').ToString('R'));
  var smallParser:string->single:=System.Single.Parse;
  var wideParser:string->real:=Double.Parse;
  Writeln(smallParser('3.5').ToString('R'),'|',wideParser('3.5').ToString('R'));
  var trySmall:SmallTry:=Single.TryParse;var tryWide:WideTry:=System.Double.TryParse;
  Writeln(trySmall('1,234.5',small),'|',small.ToString('R'),'|',tryWide('1,234.5',wide),'|',wide.ToString('R'));
end.