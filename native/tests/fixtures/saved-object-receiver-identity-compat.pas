program SavedObjectReceiverIdentity;
uses System,System.Collections.Generic;
type TypeFunction=()->System.Type;EqualityFunction=Object->boolean;HashFunction=()->integer;
IValue=interface function ReadValue:integer;end;
ValueRecord=record(IValue)
 public n:integer;
 function ReadValue:integer:=n;
 function Equals(other:Object):boolean;override;begin n+=1;Result:=True;end;
 function GetHashCode:integer;override;begin n+=1;Result:=n;end;
end;
FixedValue=array[1..2] of integer;
begin
 var types:=EqualityComparer&<TypeFunction>.Default;
 var item:ValueRecord;var a:TypeFunction:=item.GetType;var b:TypeFunction:=item.GetType;
 var view:IValue:=item;var aliasView:=view;var boxed:Object:=view;
 var c:TypeFunction:=view.GetType;var d:TypeFunction:=aliasView.GetType;var e:TypeFunction:=boxed.GetType;
 Writeln(types.Equals(a,b),'|',types.Equals(c,d),'|',types.Equals(d,e),'|',types.GetHashCode(c)=types.GetHashCode(e));
 var first:EqualityFunction:=view.Equals;var second:EqualityFunction:=aliasView.Equals;var third:EqualityFunction:=boxed.Equals;
 var equality:=EqualityComparer&<EqualityFunction>.Default;Writeln(equality.Equals(first,second),'|',equality.Equals(second,third),'|',view.ReadValue);
 var hashOne:HashFunction:=view.GetHashCode;var hashTwo:HashFunction:=boxed.GetHashCode;
 var hashes:=EqualityComparer&<HashFunction>.Default;Writeln(hashes.Equals(hashOne,hashTwo),'|',hashes.GetHashCode(hashOne)=hashes.GetHashCode(hashTwo),'|',view.ReadValue);
 var values:=Arr(1);var arrayOne:TypeFunction:=values.GetType;var arrayTwo:TypeFunction:=values.GetType;Writeln(types.Equals(arrayOne,arrayTwo));
 var fixedArray:FixedValue;var fixedOne:TypeFunction:=fixedArray.GetType;var fixedTwo:TypeFunction:=fixedArray.GetType;Writeln(types.Equals(fixedOne,fixedTwo));
 var descriptor:=typeof(integer);var typeOne:TypeFunction:=descriptor.GetType;var typeTwo:TypeFunction:=typeof(integer).GetType;Writeln(types.Equals(typeOne,typeTwo));
end.
