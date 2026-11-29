program RoutineObjectOverloads;
uses System, System.Text;
type
 Color=(Red,Blue);
 ValueRecord=record field:integer;end;
 Parent=class end;
 Child=class(Parent) end;
 Example=class
  function Pick(value:object):string;overload;begin Result:='object';end;
  function Pick(value:string):string;overload;begin Result:='string';end;
  static function StaticPick(value:object):string;overload;begin Result:='object';end;
  static function StaticPick(value:string):string;overload;begin Result:='string';end;
 end;
function Pick(value:object):string;overload;begin Result:='object';end;
function Pick(value:string):string;overload;begin Result:='string';end;
function NumericPick(value:byte):string;overload;begin Result:='byte';end;
function NumericPick(value:object):string;overload;begin Result:='object';end;
function ParentPick(value:Parent):string;overload;begin Result:='parent';end;
function ParentPick(value:object):string;overload;begin Result:='object';end;
begin
 var n:integer:=7;var r:ValueRecord;var c:=new Child;
 Writeln(Pick(n));Writeln(Pick(True));Writeln(Pick(Red));Writeln(Pick(r));
 Writeln(Pick(Arr(1,2)));Writeln(Pick(new List<integer>));Writeln(Pick(new StringBuilder));
 Writeln(Pick((1,2)));Writeln(Pick(c));Writeln(Pick(typeof(integer)));
 Writeln(Pick('abc'));var ch:char:='x';Writeln(Pick(ch));Writeln(Pick(nil));
 Writeln(NumericPick(n));Writeln(ParentPick(c));
 var current:=new Example;Writeln(current.Pick(n),'|',current.Pick(ch));
 Writeln(Example.StaticPick(n),'|',Example.StaticPick(ch));
end.