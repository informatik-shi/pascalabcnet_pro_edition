uses System;
type Mutate=procedure(var value:integer);
 IProbe=interface
 function Add(value:integer):integer;
 procedure Step(var value:integer);
 end;
 Box=class(IProbe,IComparable<Box>,IEquatable<Box>)
 public n:integer;
 constructor Create(value:integer);begin n:=value;end;
 function Add(value:integer):integer;virtual;begin Result:=n+value;end;
 procedure Step(var value:integer);begin Inc(value,n);end;
 function CompareTo(other:Box):integer;begin if other=nil then Result:=1 else Result:=n-other.n;end;
 function Equals(other:Box):boolean;begin Result:=(other<>nil) and (n=other.n);end;
 end;
 Child=class(Box)
 public constructor Create(value:integer);begin inherited Create(value);end;
 function Add(value:integer):integer;override;begin Result:=100+n+value;end;
 end;
 Counter=record(IProbe)
 public n:integer;
 function Add(value:integer):integer;begin Result:=n+value;end;
 procedure Step(var value:integer);begin Inc(n);Inc(value,n);end;
 end;
var target:IProbe;calls:integer;
function Receiver:IProbe;begin Inc(calls);Result:=target;end;
begin
 target:=new Child(5);var addValue:integer->integer:=Receiver().Add;target:=nil;Writeln(calls,'|',addValue(2),'|',addValue(3));
 var b:=new Box(5);var comparable:IComparable<Box>:=b;var compare:Box->integer:=comparable.CompareTo;comparable:=nil;Writeln(compare(new Box(8)),'|',compare(nil));
 var equatable:IEquatable<Box>:=b;var equalsValue:Box->boolean:=equatable.Equals;equatable:=nil;Writeln(equalsValue(new Box(5)),'|',equalsValue(new Box(6)));
 target:=b;var step:Mutate:=target.Step;var x:=10;step(x);Writeln(x);b.n:=7;step(x);Writeln(x);
 var valueRecord:Counter;valueRecord.n:=3;var recordTarget:IProbe:=valueRecord;var recordStep:Mutate:=recordTarget.Step;var recordAdd:integer->integer:=recordTarget.Add;recordTarget:=nil;var y:=0;recordStep(y);recordStep(y);Writeln(y,'|',recordAdd(0),'|',valueRecord.n);
end.