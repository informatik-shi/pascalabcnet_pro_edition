uses System;
type IntArray=array of integer;StringMatrix=array[,] of string;Jagged=array of IntArray;Fixed=array[1..2] of integer;PointerType=^integer;
procedure Show(t:System.Type);
begin
 Writeln(t.IsArray,'|',t.GetElementType=nil,'|',t.IsPointer,'|',t.HasElementType);
 if t.GetElementType<>nil then Writeln(t.GetElementType.Name);
 if t.IsArray then Writeln(t.GetArrayRank());
end;
begin
 Show(typeof(System.Type));Show(typeof(IntArray).GetType);Show(Arr(1).GetType);
 Show(typeof(integer));Show(typeof(IntArray));Show(typeof(StringMatrix));Show(typeof(Jagged));Show(typeof(Fixed));Show(typeof(PointerType));
 var t:=typeof(StringMatrix);var rank:()->integer:=t.GetArrayRank;var element:()->System.Type:=t.GetElementType;t:=typeof(integer);Writeln(rank(),'|',element().Name);
end.