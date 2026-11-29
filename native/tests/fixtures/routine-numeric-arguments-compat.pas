program RoutineNumericArguments;
uses System;
type Example=class
 function Fixed(value:byte):integer;begin Result:=value;end;
 static function Narrow(value:smallint):integer;begin Result:=value;end;
end;
function Fixed(value:byte):integer;begin Result:=value;end;
function Pick(value:byte):string;overload;begin Result:='byte';end;
function Pick(value:smallint):string;overload;begin Result:='smallint';end;
function Prefer(value:byte):string;overload;begin Result:='byte';end;
function Prefer(value:int64):string;overload;begin Result:='int64';end;
function FloatInput(value:single):single;begin Result:=value;end;
function FloatKind(value:single):string;overload;begin Result:='single';end;
function FloatKind(value:real):string;overload;begin Result:='real';end;
begin
 var negative:integer:=-1;var wide:int64:=1;var overflow:=65537;
 Writeln(Fixed(negative));Writeln(Pick(wide),'|',Prefer(negative));
 var exampleValue:=new Example;Writeln(exampleValue.Fixed(negative),'|',Example.Narrow(overflow));
 Writeln(FloatInput(Double.MaxValue).ToString('R'));
 var realInput:real:=1;Writeln(FloatKind(negative),'|',FloatKind(realInput));
end.