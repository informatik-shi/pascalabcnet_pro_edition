program SFPrintScalarStateReference;
uses SF;
type Own=class
  function Pr:integer:=71;
  function Prln:integer:=72;
end;
function Source:integer;begin Write('S');Result:=7;end;
function Pr(x:integer):integer:=x+100;
begin
  var result:=Source.Pr;Writeln('|',result);Writeln(Pr(2));
  var instance:=new Own;Writeln(instance.Pr,'|',instance.Prln);
  PrintDelimDefault:='|';var value:=3;var same:=value.Pr;Writeln(same);
  var text:string[5]:='abc';var rendered:=text.Pr;Writeln('|',rendered.GetType.Name);
end.