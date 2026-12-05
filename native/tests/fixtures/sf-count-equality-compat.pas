program SFCountEqualityReference;
uses SF,System,System.Collections.Generic;
var typedCalls,objectCalls,recordCalls:integer;
type Item=class(IEquatable<Item>)
public
  function Equals(other:Item):boolean;
  begin Inc(typedCalls);Result:=False;end;
  function Equals(other:Object):boolean;override;
  begin Inc(objectCalls);Result:=True;end;
end;
Entry=record
  State:integer;
  function Equals(other:Object):boolean;override;
  begin Inc(recordCalls);Inc(State);Result:=True;end;
end;
function AddOne(n:integer):integer:=n+1;
begin
  var a:=new Item;var b:=new Item;var values:=Arr(a,b,a);
  Writeln(values.Cnt(a),'|',typedCalls,'|',objectCalls);
  Writeln(values.CountOf(a),'|',typedCalls,'|',objectCalls);
  var first:Entry;first.State:=7;var entries:=Arr(first,first);
  Writeln(entries.Cnt(first),'|',recordCalls,'|',entries[0].State,'|',first.State);
  var f:integer->integer:=AddOne;var g:integer->integer:=AddOne;
  var fs:=Arr(f,g);Writeln(fs.Cnt(f),'|',fs.CountOf(g));
  var nilWord:string:=nil;var words:array of string:=('aa',nil,nil);Writeln(words.Cnt(nilWord),'|',words.CountOf(nil));
end.