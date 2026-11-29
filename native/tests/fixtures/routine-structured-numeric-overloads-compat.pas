program RoutineStructuredNumericOverloads;
uses System.Numerics;
type Example=class
 function Pick(value:decimal):string;overload;begin Result:='decimal';end;
 function Pick(value:string):string;overload;begin Result:='string';end;
 static function PickComplex(value:Complex):string;overload;begin Result:='complex';end;
 static function PickComplex(value:string):string;overload;begin Result:='string';end;
end;
function DecPick(value:decimal):string;overload;begin Result:='decimal';end;
function DecPick(value:string):string;overload;begin Result:='string';end;
function ComplexPick(value:Complex):string;overload;begin Result:='complex';end;
function ComplexPick(value:string):string;overload;begin Result:='string';end;
function Prefer(value:decimal):string;overload;begin Result:='decimal';end;
function Prefer(value:real):string;overload;begin Result:='real';end;
begin
 var n:integer:=7;var u:uint64:=8;var ch:char:='A';var f:real:=1.5;var s:single:=2.5;
 Writeln(DecPick(n),'|',DecPick(u),'|',DecPick(ch));
 Writeln(ComplexPick(n),'|',ComplexPick(f),'|',ComplexPick(s));
 Writeln(ComplexPick((1,2)),'|',ComplexPick((1.5,2)),'|',ComplexPick((1,2.5)));
 Writeln(Prefer(n),'|',Prefer(f));
 var current:=new Example;Writeln(current.Pick(n),'|',current.Pick(ch));
 Writeln(Example.PickComplex(n),'|',Example.PickComplex((1,2)));
end.