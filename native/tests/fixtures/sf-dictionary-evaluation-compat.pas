program SFDictionaryEvaluationReference;
uses SF;
var sourceCalls,keyFactories,valueFactories:integer;
var values:=Arr(1,2);
function Source:array of integer;
begin Inc(sourceCalls);Result:=values;end;
function KeyFactory:integer->integer;
begin Inc(keyFactories);values[0]:=7;Result:=x->x;end;
function ValueFactory:integer->string;
begin Inc(valueFactories);values[1]:=8;Result:=x->'v'+x;end;
begin
  var d:=Source.ToD(KeyFactory,ValueFactory);Writeln(d[8],'|',d.Count,'|',sourceCalls,'|',keyFactories,'|',valueFactories);
  var nilValue:integer->string:=x->nil;var second:=Arr(1).ToD(x->x,nilValue);Writeln(second[1]=nil);
end.