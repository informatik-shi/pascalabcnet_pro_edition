program PropertyIndexSelectionCompatibility;
uses System,System.Reflection;
type
 BaseProbe=class
 public
  function ReadInteger(n:integer):integer:=n;
  property Item[n:integer]:integer read ReadInteger;
  property Plain:integer read 1;
 end;
 WideProbe=class(BaseProbe)
 public
  function ReadWide(n:int64):integer:=2;
  property Item[n:int64]:integer read ReadWide;
 end;
 ParentItem=class end;
 ChildItem=class(ParentItem)end;
 ClassBase=class
 public
  function ReadParent(n:ParentItem):integer:=1;
  property Item[n:ParentItem]:integer read ReadParent;
 end;
 ClassChild=class(ClassBase)
 public
  function ReadObject(n:Object):integer:=2;
  property Item[n:Object]:integer read ReadObject;
 end;
 MixedBase=class
 public
  function ReadValue(a:integer;b:int64):integer:=1;
  property Item[a:integer;b:int64]:integer read ReadValue;
 end;
 MixedChild=class(MixedBase)
 public
  function ReadOther(a:int64;b:integer):integer:=2;
  property Item[a:int64;b:integer]:integer read ReadOther;
 end;
 ShortBase=class
 public
  function ReadValue(a:smallint):integer:=1;
  property Item[a:smallint]:integer read ReadValue;
 end;
 WordChild=class(ShortBase)
 public
  function ReadOther(a:word):integer:=2;
  property Item[a:word]:integer read ReadOther;
 end;
 CharBase=class
 public
  function ReadValue(a:char):integer:=1;
  property Item[a:char]:integer read ReadValue;
 end;
 CharWordChild=class(CharBase)
 public
  function ReadOther(a:word):integer:=2;
  property Item[a:word]:integer read ReadOther;
 end;
 IItem=interface function ReadItem:integer;end;
 ConcreteItem=class(IItem) public function ReadItem:integer:=3;end;
 InterfaceProbe=class
 public
  function ReadValue(n:IItem):integer:=1;
  property Item[n:IItem]:integer read ReadValue;
 end;
 ComparableProbe=class
 public
  function ReadValue(n:System.IComparable<integer>):integer:=1;
  property Item[n:System.IComparable<integer>]:integer read ReadValue;
 end;
procedure Report(owner:System.Type;name:string;filter:array of System.Type;resultType:System.Type);
begin
  var p:PropertyInfo;
  if resultType=nil then p:=owner.GetProperty(name,filter)
  else p:=owner.GetProperty(name,resultType,filter);
  if p=nil then Writeln('nil') else Writeln(p.ToString,'|',p.DeclaringType.Name);
end;
begin
 var filters:=new System.Type[1];
 filters[0]:=typeof(byte);
 Report(typeof(WideProbe),'Item',filters,nil);
 filters[0]:=typeof(integer);
 Report(typeof(WideProbe),'Item',filters,nil);
 filters[0]:=typeof(int64);
 Report(typeof(WideProbe),'Item',filters,nil);
 filters[0]:=typeof(single);
 Report(typeof(WideProbe),'Item',filters,nil);
 Report(typeof(WideProbe),'Item',filters,typeof(string));
 filters[0]:=typeof(ChildItem);
 Report(typeof(ClassChild),'Item',filters,nil);
 filters[0]:=typeof(ParentItem);
 Report(typeof(ClassChild),'Item',filters,nil);
 filters[0]:=typeof(Object);
 Report(typeof(ClassChild),'Item',filters,nil);
 filters[0]:=typeof(integer);
 Report(typeof(ClassChild),'Item',filters,nil);
 Report(typeof(WideProbe),'Plain',new System.Type[0],nil);
 Report(typeof(WideProbe),'Plain',filters,nil);

 filters[0]:=typeof(byte);

 var noResult:System.Type;
 var selected:=typeof(WideProbe).GetProperty('Item',noResult,filters);
 Writeln(selected.ToString,'|',selected.DeclaringType.Name);
 Writeln(selected=typeof(WideProbe).GetProperty('Item',typeof(integer),filters));
 Writeln(filters[0].Name);
 Writeln(typeof(WideProbe).GetProperty('Plain',nil,new System.Type[0]).Name);
 var two:=new System.Type[2];two[0]:=typeof(byte);two[1]:=typeof(byte);
 Report(typeof(MixedChild),'Item',two,nil);
 Report(typeof(WordChild),'Item',filters,nil);
 Report(typeof(CharWordChild),'Item',filters,nil);
 filters[0]:=typeof(char);
 Report(typeof(CharWordChild),'Item',filters,nil);
 filters[0]:=typeof(word);
 Report(typeof(CharWordChild),'Item',filters,nil);
 filters[0]:=typeof(ConcreteItem);
 Report(typeof(InterfaceProbe),'Item',filters,nil);
 filters[0]:=typeof(integer);
 Report(typeof(ComparableProbe),'Item',filters,nil);
end.
