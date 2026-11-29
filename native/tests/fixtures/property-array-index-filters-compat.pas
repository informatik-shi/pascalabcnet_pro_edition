program PropertyArrayIndexFilters;
uses System,System.Reflection;
type
 ParentItem=class end;
 ChildItem=class(ParentItem)end;
 ValueItem=record n:integer;end;
 FixedValue=array[1..2] of integer;FixedList=array of FixedValue;
 IntegerJagged=array of array of integer;
 StringJagged=array of array of string;
 StringMatrix=array[,] of string;
 StringArray=array of string;
 IntegerArray=array of integer;
 ValueArray=array of ValueItem;
 ChildArray=array of ChildItem;
 ObjectArray=array of Object;
 ParentMatrix=array[,] of ParentItem;ChildMatrix=array[,] of ChildItem;
 ObjectProbe=class public
  function ReadValue(a:array of Object):integer:=1;
  property Item[a:array of Object]:integer read ReadValue;
 end;
 ParentProbe=class public
  function ReadValue(a:array of ParentItem):integer:=1;
  property Item[a:array of ParentItem]:integer read ReadValue;
 end;
 JaggedProbe=class public
  function ReadValue(a:array of array of Object):integer:=1;
  property Item[a:array of array of Object]:integer read ReadValue;
 end;
 StringProbe=class(ObjectProbe) public
  function ReadString(a:StringArray):integer:=2;
  property Item[a:StringArray]:integer read ReadString;
 end;
 MatrixProbe=class public
  function ReadMatrix(a:ParentMatrix):integer:=1;
  property Item[a:ParentMatrix]:integer read ReadMatrix;
 end;
procedure Show(ownerType,indexType:System.Type);
begin
 var p:=ownerType.GetProperty('Item',Arr(indexType));Writeln(p<>nil);
end;
begin
 Show(typeof(ObjectProbe),typeof(ObjectArray));
 Show(typeof(ObjectProbe),typeof(StringArray));
 Show(typeof(ObjectProbe),typeof(IntegerArray));
 Show(typeof(ObjectProbe),typeof(ValueArray));
 Show(typeof(ObjectProbe),typeof(FixedList));
 Show(typeof(ObjectProbe),typeof(ChildArray));
 Show(typeof(ObjectProbe),typeof(StringMatrix));
 Show(typeof(ObjectProbe),typeof(IntegerJagged));
 Show(typeof(ParentProbe),typeof(ChildArray));
 Show(typeof(ParentProbe),typeof(ObjectArray));
 Show(typeof(JaggedProbe),typeof(StringJagged));
 Show(typeof(JaggedProbe),typeof(IntegerJagged));
 Show(typeof(MatrixProbe),typeof(ChildMatrix));
 Show(typeof(MatrixProbe),typeof(ChildArray));
 Writeln(typeof(StringProbe).GetProperty('Item',Arr(typeof(StringArray))).DeclaringType.Name);
 Writeln(typeof(StringProbe).GetProperty('Item',Arr(typeof(ChildArray))).DeclaringType.Name);
end.