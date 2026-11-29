program ObjectVirtualIdentity;
uses System,System.Collections.Generic;
type Key=class
 public
  n:integer;
  constructor Create(value:integer);begin n:=value;end;
  function Equals(other:Object):boolean;override;
  begin Result:=(other<>nil) and (Key(other).n=n);end;
  function GetHashCode:integer;override;begin Result:=n;end;
 end;
 Derived=class(Key)
 public
  constructor Create(value:integer);begin inherited Create(value);end;
  function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;
  function GetHashCode:integer;override;begin Result:=inherited GetHashCode;end;
 end;
 Identity=class
 public
  function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;
  function GetHashCode:integer;override;begin Result:=inherited GetHashCode;end;
 end;
 Plain=class end;
 Always=class
 public
  function Equals(other:Object):boolean;override;begin Result:=True;end;
  function GetHashCode:integer;override;begin Result:=-17;end;
 end;
 NewSlot=class
 public
  function Equals(other:Object):boolean;virtual;begin Result:=True;end;
  function GetHashCode:integer;virtual;begin Result:=11;end;
 end;
 NewSlotChild=class(NewSlot)
 public
  function Equals(other:Object):boolean;override;begin Result:=True;end;
  function GetHashCode:integer;override;begin Result:=12;end;
 end;
 Dual=class(IEquatable<Dual>)
 public
  function Equals(other:Dual):boolean;begin Result:=False;end;
  function Equals(other:Object):boolean;override;begin Result:=True;end;
  function GetHashCode:integer;override;begin Result:=23;end;
 end;
begin
 var first:=new Key(7);var same:=new Key(7);var different:=new Key(8);
 Writeln(first.Equals(same),'|',first.Equals(different),'|',first.GetHashCode);
 var boxed:Object:=first;
 Writeln(boxed.Equals(same),'|',boxed.Equals(different),'|',boxed.GetHashCode);
 Writeln(EqualityComparer&<Key>.Default.Equals(first,same),'|',EqualityComparer&<Key>.Default.GetHashCode(first));
 Writeln(EqualityComparer&<Object>.Default.Equals(boxed,same),'|',EqualityComparer&<Object>.Default.GetHashCode(boxed));
 var child:=new Derived(7);var parent:Key:=child;
 Writeln(parent.Equals(same),'|',parent.GetHashCode,'|',Object(child).Equals(first));
 var equalsValue:Object->boolean:=parent.Equals;var hashValue:()->integer:=parent.GetHashCode;
 parent:=different;Writeln(equalsValue(same),'|',equalsValue(different),'|',hashValue());
 var objectEquals:Object->boolean:=boxed.Equals;var objectHash:()->integer:=boxed.GetHashCode;
 boxed:=different;Writeln(objectEquals(same),'|',objectEquals(different),'|',objectHash());
 var list:=new List<Key>;list.Add(first);Writeln(list.Contains(same),'|',list.Contains(different));
 var keys:=new HashSet<Key>;Writeln(keys.Add(first),'|',keys.Add(same),'|',keys.Add(different),'|',keys.Count);
 var objects:=new HashSet<Object>;Writeln(objects.Add(first),'|',objects.Add(same),'|',objects.Add(different),'|',objects.Count);
 var dictionary:=new Dictionary<Key,string>;dictionary.Add(first,'found');Writeln(dictionary[same]);
 var tupleFirst:=(first,1);var tupleSame:=(same,1);Writeln(tupleFirst.Equals(tupleSame),'|',tupleFirst.GetHashCode=tupleSame.GetHashCode);
 var identityValue:=new Identity;var identityOther:=new Identity;
 Writeln(identityValue.Equals(identityValue),'|',identityValue.Equals(identityOther),'|',identityValue.Equals(nil),'|',identityValue.GetHashCode=Object(identityValue).GetHashCode);
 var plainValue:=new Plain;var plainOther:=new Plain;
 Writeln(plainValue.Equals(plainValue),'|',plainValue.Equals(plainOther),'|',plainValue.GetHashCode=Object(plainValue).GetHashCode);
 var plainEquals:Object->boolean:=plainValue.Equals;var plainHash:()->integer:=plainValue.GetHashCode;
 Writeln(plainEquals(plainValue),'|',plainEquals(plainOther),'|',plainHash()=Object(plainValue).GetHashCode);
 var alwaysValue:Object:=new Always;
 Writeln(alwaysValue.Equals(1),'|',alwaysValue.Equals('abc'),'|',alwaysValue.Equals(nil),'|',alwaysValue.GetHashCode);
 Writeln(EqualityComparer&<Object>.Default.Equals(alwaysValue,nil),'|',EqualityComparer&<Object>.Default.Equals(nil,alwaysValue));
 var hiddenValue:=new NewSlot;var hiddenChild:=new NewSlotChild;
 Writeln(hiddenValue.Equals(1),'|',hiddenValue.GetHashCode,'|',Object(hiddenValue).Equals(1));
 Writeln(hiddenChild.Equals(1),'|',hiddenChild.GetHashCode,'|',Object(hiddenChild).Equals(1));
 var dualValue:=new Dual;var dualOther:=new Dual;
 Writeln(EqualityComparer&<Dual>.Default.Equals(dualValue,dualOther),'|',EqualityComparer&<Object>.Default.Equals(dualValue,dualOther),'|',EqualityComparer&<Dual>.Default.GetHashCode(dualValue));
end.
