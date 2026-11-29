program SavedObjectMethodIdentity;
uses System,System.Collections.Generic;
type EqualityFunction=Object->boolean;HashFunction=()->integer;TypeFunction=()->System.Type;
OwnerValue=class end;
DerivedValue=class(OwnerValue)
 public hits:integer;
 function Equals(other:Object):boolean;override;begin hits+=1;Result:=True;end;
 function GetHashCode:integer;override;begin hits+=1;Result:=17;end;
end;
begin
 var owner:=new DerivedValue;var baseView:OwnerValue:=owner;var boxed:Object:=owner;
 var a:EqualityFunction:=owner.Equals;var b:EqualityFunction:=baseView.Equals;var c:EqualityFunction:=boxed.Equals;
 var equality:=EqualityComparer&<EqualityFunction>.Default;
 Writeln(equality.Equals(a,b),'|',equality.Equals(b,c),'|',equality.GetHashCode(a)=equality.GetHashCode(c),'|',owner.hits);
 var d:HashFunction:=owner.GetHashCode;var e:HashFunction:=baseView.GetHashCode;var f:HashFunction:=boxed.GetHashCode;
 var hashes:=EqualityComparer&<HashFunction>.Default;
 Writeln(hashes.Equals(d,e),'|',hashes.Equals(e,f),'|',hashes.GetHashCode(d)=hashes.GetHashCode(f),'|',owner.hits);
 var g:TypeFunction:=owner.GetType;var h:TypeFunction:=baseView.GetType;var i:TypeFunction:=boxed.GetType;
 var types:=EqualityComparer&<TypeFunction>.Default;
 Writeln(types.Equals(g,h),'|',types.Equals(h,i),'|',types.GetHashCode(g)=types.GetHashCode(i));
 Writeln((new HashSet<EqualityFunction>(Arr(a,b,c))).Count,'|',(new HashSet<HashFunction>(Arr(d,e,f))).Count,'|',(new HashSet<TypeFunction>(Arr(g,h,i))).Count);
 Writeln(a(nil),'|',d(),'|',g()=typeof(DerivedValue),'|',owner.hits);
 var another:=new DerivedValue;var j:EqualityFunction:=another.Equals;var k:HashFunction:=another.GetHashCode;var l:TypeFunction:=another.GetType;
 Writeln(equality.Equals(a,j),'|',hashes.Equals(d,k),'|',types.Equals(g,l));
end.
