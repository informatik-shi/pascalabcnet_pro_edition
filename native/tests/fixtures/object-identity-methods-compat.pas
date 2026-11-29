program ObjectIdentityMethods;
uses System,System.Collections.Generic,System.Reflection;
type Shade=(Red,Blue);ValueRecord=record n:integer;end;Probe=class public property Value:integer read 1;end;
procedure Show(first,second:Object);
begin Writeln(first.Equals(second),'|',first.GetHashCode=EqualityComparer&<Object>.Default.GetHashCode(first));end;
begin
 Show(1,1);Show(1,int64(1));Show('abc','abc');Show(Red,Red);Show(Red,0);
 var a:ValueRecord;a.n:=7;var b:=a;Show(a,b);
 var tupleValue:=(1,'a');Show(tupleValue,(1,'a'));
 var list:=new List<integer>;Show(list,list);Show(list,new List<integer>);
 var propertyValue:=typeof(Probe).GetProperty('Value');Show(propertyValue,typeof(Probe).GetProperty('Value'));
 var boxed:Object:=1;var equalValue:Object->boolean:=boxed.Equals;var hashValue:()->integer:=boxed.GetHashCode;boxed:='later';Writeln(equalValue(1),'|',equalValue(int64(1)),'|',hashValue()=1);
end.