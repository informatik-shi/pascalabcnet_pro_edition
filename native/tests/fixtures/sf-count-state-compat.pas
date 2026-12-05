program SFCountStateReference;
uses SF,System;
type Holder=class
public
  function Cnt(value:integer):integer:=value+100;
  function CountOf(value:integer):integer:=value+200;
end;
begin
  var text:='abaca';var limited:string[5]:='abaca';Writeln(text.Cnt('a'),'|',limited.Cnt('a'));
  var fixedValues:array[2..4] of integer;fixedValues[2]:=2;fixedValues[3]:=1;fixedValues[4]:=2;Writeln(fixedValues.Cnt(2),'|',fixedValues.CountOf(2));
  var instance:=new Holder;Writeln(instance.Cnt(3),'|',instance.CountOf(3));
end.