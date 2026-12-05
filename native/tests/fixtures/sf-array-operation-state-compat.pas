program SFArrayOperationStateReference;
uses SF;
procedure Tr(n:integer);
begin Writeln('local:',n);end;
type Holder=class
public
  function Tr(n:integer):integer:=n+10;
  function Filt(n:integer):integer:=n+20;
  function Rev:integer:=30;
end;
begin
  var a:=Arr(1,2,3);var list:=new List<integer>(a);Writeln(list.Rev.JtS(','));
  var fixedValues:array[2..4] of integer;fixedValues[2]:=1;fixedValues[3]:=2;fixedValues[4]:=3;Writeln(fixedValues.Rev.JtS(','));
  var text:='abc';var limited:string[4]:='abca';Writeln(text.Rev.JtS,'|',limited.Rev.JtS);
  Tr(7);SF.Tr(a,x->x+1);Writeln(a.JtS(','));
  var instance:=new Holder;Writeln(instance.Tr(1),'|',instance.Filt(1),'|',instance.Rev);
end.