program SFProjectionCallablesReference;
uses SF,System;
type Holder=class
public
  function Sel(value:integer):integer:=value+10;
  function Wh(value:integer):integer:=value+20;
  function SelM(value:integer):integer:=value+30;
end;
function Selector:integer->integer:=x->x*2;
begin
  var a:=Arr(1,2,3);var map:Func<integer,integer>:=Selector;var pred:(integer,integer)->boolean:=(x,i)->i<>1;
  Writeln(a.Sel(map).Wh(pred).JtS(','));
  var flat:integer->sequence of integer:=x->Arr(x,x+10);Writeln(a.SelM(flat).JtS(','));
  Writeln(a.Sel(Selector).JtS(','));
  var instance:=new Holder;Writeln(instance.Sel(1),'|',instance.Wh(1),'|',instance.SelM(1));
end.