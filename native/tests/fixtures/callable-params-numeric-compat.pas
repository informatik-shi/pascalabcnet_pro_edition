program CallableParamsNumeric;
uses System;
type Total=function(params values:array of byte):integer;
     Describe=function(params values:array of uint64):string;
var calls:integer;
function SumValues(params values:array of byte):integer;
begin Result:=0;foreach var value in values do Result+=value;end;
function DescribeValues(params values:array of uint64):string;
begin Result:=values.JoinToString('|');end;
function Next:int64;begin calls+=1;Result:=4294967295;end;
begin
 var totalFn:Total:=SumValues;var describeFn:Describe:=DescribeValues;
 var negative:integer:=-1;var signed:int64:=-1;
 Writeln(totalFn(negative,256,257),'|',totalFn(),'|',totalFn(Arr&<byte>(1,2)));
 Writeln(describeFn(-1,negative,signed));
 var callback:()->int64:=Next;Writeln(totalFn(callback),'|',calls);
 Writeln(SumValues(negative,256,257),'|',DescribeValues(-1,negative,signed));
end.