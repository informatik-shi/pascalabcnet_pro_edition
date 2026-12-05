program SFDictionaryReference;
uses SF;
var keyCalls,valueCalls:integer;
function Key(x:integer):string;
begin Inc(keyCalls);Result:='key'+x;end;
function Value(x:integer):integer;
begin Inc(valueCalls);Result:=x*10;end;
begin
  var a:=Arr(1,2,3);var d:=a.ToD(Key);Writeln(d['key2'],'|',d.Count,'|',keyCalls);
  var selected:=a.ToD(Key,Value);Writeln(selected['key3'],'|',selected.Count,'|',keyCalls,'|',valueCalls);
  a[1]:=99;Writeln(d['key2'],'|',selected['key2']);
  var empty:=new integer[0];Writeln(empty.ToD(Key).Count,'|',keyCalls);
  var fixedValues:array[2..3] of integer;fixedValues[2]:=7;fixedValues[3]:=8;Writeln(fixedValues.ToD(x->x)[7]);
end.