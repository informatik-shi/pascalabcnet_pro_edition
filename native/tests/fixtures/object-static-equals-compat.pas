program StaticObjectEquality;
uses System,System.Collections.Generic;
type ObjectAlias=Object;Shade=(Red,Blue);ValueRecord=record n:integer;end;
 FalseValue=class public function Equals(other:Object):boolean;override;begin Write('E');Result:=False;end;end;
 AlwaysValue=class public function Equals(other:Object):boolean;override;begin Write('A');Result:=True;end;end;
function LeftValue:Object;begin Write('L');Result:=nil;end;
function RightValue:Object;begin Write('R');Result:=nil;end;
begin
 var first:Object:=new FalseValue;var second:Object:=new FalseValue;
 Writeln(Object.Equals(first,first));Writeln(Object.Equals(first,second));
 Writeln(first.Equals(first));Writeln(EqualityComparer&<Object>.Default.Equals(first,first));
 Writeln(Object.Equals(first,nil),'|',Object.Equals(nil,first),'|',Object.Equals(nil,nil));
 Writeln(Object.Equals(LeftValue(),RightValue()));
 var method:(Object,Object)->boolean:=Object.Equals;
 Writeln(method(1,1),'|',method(1,int64(1)),'|',method(nil,nil));
 var aliasMethod:(Object,Object)->boolean:=ObjectAlias.Equals;
 var qualifiedMethod:(Object,Object)->boolean:=System.Object.Equals;
 Writeln(aliasMethod('abc','abc'),'|',qualifiedMethod(Red,Red),'|',qualifiedMethod(Red,0));
 var value:ValueRecord;value.n:=7;var copy:=value;
 Writeln(Object.Equals(value,copy));
 var data:=Arr(1,2);Writeln(Object.Equals(data,data),'|',Object.Equals(data,Arr(1,2)));
 var list:=new List<integer>;Writeln(Object.Equals(list,list),'|',Object.Equals(list,new List<integer>));
 Writeln(Object.Equals(typeof(integer),typeof(integer)),'|',Object.Equals(typeof(integer),typeof(int64)));
 var alwaysObject:Object:=new AlwaysValue;
 Writeln(Object.Equals(alwaysObject,1),'|',Object.Equals(1,alwaysObject));
 Writeln(Object.Equals(alwaysObject,nil),'|',Object.Equals(nil,alwaysObject));
end.