program RecordVirtualIdentity;
uses System,System.Collections.Generic;
type ValueRecord=record
 n:integer;
 function Equals(other:Object):boolean;override;begin Result:=(other<>nil) and (ValueRecord(other).n mod 10=n mod 10);end;
 function GetHashCode:integer;override;begin Result:=n mod 10;end;
end;
 AlwaysRecord=record
 function Equals(other:Object):boolean;override;begin Result:=True;end;
 function GetHashCode:integer;override;begin Result:=-17;end;
end;
 CounterValue=record
 n:integer;
 function Equals(other:Object):boolean;override;begin n+=1;Result:=True;end;
 function GetHashCode:integer;override;begin n+=1;Result:=n;end;
end;
 Dual=record(IEquatable<Dual>)
 function Equals(other:Dual):boolean;begin Result:=False;end;
 function Equals(other:Object):boolean;override;begin Result:=True;end;
 function GetHashCode:integer;override;begin Result:=23;end;
end;
 TouchOther=record
 n:integer;
 function Equals(other:Object):boolean;override;begin Result:=other.GetHashCode>0;end;
 function GetHashCode:integer;override;begin n+=1;Result:=n;end;
end;
begin
 var first:ValueRecord;first.n:=7;var same:=first;same.n:=17;var different:=first;different.n:=8;
 Writeln(first.Equals(same),'|',first.Equals(different),'|',first.GetHashCode);
 var boxed:Object:=first;Writeln(boxed.Equals(same),'|',boxed.Equals(different),'|',boxed.GetHashCode);
 Writeln(EqualityComparer&<ValueRecord>.Default.Equals(first,same),'|',EqualityComparer&<ValueRecord>.Default.GetHashCode(first));
 Writeln(EqualityComparer&<Object>.Default.Equals(boxed,same),'|',EqualityComparer&<Object>.Default.GetHashCode(boxed));
 var list:=new List<ValueRecord>;list.Add(first);Writeln(list.Contains(same),'|',list.Contains(different));
 var keys:=new HashSet<ValueRecord>;Writeln(keys.Add(first),'|',keys.Add(same),'|',keys.Add(different),'|',keys.Count);
 var objects:=new HashSet<Object>;Writeln(objects.Add(first),'|',objects.Add(same),'|',objects.Add(different),'|',objects.Count);
 var dictionary:=new Dictionary<ValueRecord,string>;dictionary.Add(first,'found');Writeln(dictionary[same]);
 var tupleFirst:=(first,1);var tupleSame:=(same,1);Writeln(tupleFirst.Equals(tupleSame),'|',tupleFirst.GetHashCode=tupleSame.GetHashCode);
 var always:AlwaysRecord;var alwaysBox:Object:=always;Writeln(alwaysBox.Equals(1),'|',alwaysBox.Equals(nil),'|',alwaysBox.GetHashCode);
 Writeln(EqualityComparer&<Object>.Default.Equals(alwaysBox,nil));
 var counter:CounterValue;counter.n:=7;
 Writeln(counter.GetHashCode,'|',counter.n);
 var counterBox:Object:=counter;Writeln(counterBox.GetHashCode,'|',counterBox.GetHashCode,'|',counter.n);
 Writeln(EqualityComparer&<CounterValue>.Default.GetHashCode(counter),'|',counter.n);
 Writeln(EqualityComparer&<CounterValue>.Default.Equals(counter,counter),'|',counter.n);
 Writeln(counterBox.Equals(nil),'|',counterBox.GetHashCode,'|',counter.n);
 var directHash:()->integer:=counter.GetHashCode;counter.n:=100;Writeln(directHash(),'|',counter.n);
 var objectHash:()->integer:=counterBox.GetHashCode;Writeln(objectHash(),'|',counterBox.GetHashCode);
 Writeln(EqualityComparer&<Object>.Default.GetHashCode(counterBox),'|',EqualityComparer&<Object>.Default.GetHashCode(counterBox),'|',counter.n);
 var dualValue:Dual;var dualOther:Dual;
 Writeln(EqualityComparer&<Dual>.Default.Equals(dualValue,dualOther),'|',EqualityComparer&<Object>.Default.Equals(dualValue,dualOther),'|',EqualityComparer&<Dual>.Default.GetHashCode(dualValue));
 var left:TouchOther;left.n:=7;var right:TouchOther;right.n:=8;
 Writeln(EqualityComparer&<TouchOther>.Default.Equals(left,right),'|',left.n,'|',right.n);
 var leftBox:Object:=left;var rightBox:Object:=right;
 Writeln(leftBox.Equals(rightBox),'|',rightBox.GetHashCode,'|',left.n,'|',right.n);
end.
