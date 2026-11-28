program PropertyReturnFilterCompatibility;
uses System,System.Reflection;
type
 ParentItem=class end;
 ChildItem=class(ParentItem)end;
 Probe=class
 public
  property Number:integer read 1;
  property Text:string read 'text';
  property Item:ChildItem read new ChildItem;
 end;
 ChildProbe=class(Probe)
 public
  property Number:string read 'hidden';
 end;
 IndexBase=class
 public
  function ReadNumber(n:integer):integer:=n;
  property Indexed[n:integer]:integer read ReadNumber;
 end;
 IndexChild=class(IndexBase)
 public
  function ReadText(n:string):integer:=1;
  property Indexed[n:string]:integer read ReadText;
 end;
procedure Report(owner:System.Type;name:string;resultType:System.Type);
begin
  var p:=owner.GetProperty(name,resultType);
  if p=nil then Writeln(name,'>',resultType.Name,'|nil')
  else Writeln(name,'>',resultType.Name,'|',p.ToString,'|',p.DeclaringType.Name);
end;
begin
 Report(typeof(Probe),'Number',typeof(boolean));
 Report(typeof(Probe),'Number',typeof(char));
 Report(typeof(Probe),'Number',typeof(shortint));
 Report(typeof(Probe),'Number',typeof(byte));
 Report(typeof(Probe),'Number',typeof(smallint));
 Report(typeof(Probe),'Number',typeof(word));
 Report(typeof(Probe),'Number',typeof(integer));
 Report(typeof(Probe),'Number',typeof(longword));
 Report(typeof(Probe),'Number',typeof(int64));
 Report(typeof(Probe),'Number',typeof(uint64));
 Report(typeof(Probe),'Number',typeof(single));
 Report(typeof(Probe),'Number',typeof(real));
 Report(typeof(Probe),'Number',typeof(Object));
 Report(typeof(Probe),'Text',typeof(string));
 Report(typeof(Probe),'Text',typeof(Object));
 Report(typeof(Probe),'Item',typeof(ChildItem));
 Report(typeof(Probe),'Item',typeof(ParentItem));
 Report(typeof(Probe),'Item',typeof(Object));
 Report(typeof(ChildProbe),'Number',typeof(integer));
 Report(typeof(ChildProbe),'Number',typeof(string));
 Report(typeof(ChildProbe),'Number',typeof(Object));
 Report(typeof(ChildProbe),'missing',typeof(integer));
 Report(typeof(IndexChild),'Indexed',typeof(integer));


end.
