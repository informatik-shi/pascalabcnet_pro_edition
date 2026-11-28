program ParameterInfoCompatibility;
uses System,System.Reflection;
type
 Probe=class
 public
  function ReadNumber(FirstIndex:integer):integer:=FirstIndex;
  function ReadText(SearchKey:string):string:=SearchKey;
  procedure WriteNumber(LastIndex:integer;value:integer):=exit;
  function ReadPair(NumberIndex:integer;TextIndex:string):string:=TextIndex;
  static function ReadShared(SharedIndex:word):word:=SharedIndex;
  property Number[position:integer]:integer read ReadNumber;
  property Text[query:string]:string read ReadText;
  property Target[position:integer]:integer write WriteNumber;
  property Expression[ItemIndex:integer]:integer read ItemIndex*2;
  property Pair[first:integer;second:string]:string read ReadPair;
  static property Shared[position:word]:word read ReadShared;
  property Plain:integer read 1;
 end;
 ChildProbe=class(Probe)
 public
  property Extra:integer read 2;
 end;
begin
 foreach var propertyInfo in typeof(Probe).GetProperties do
 begin
  var parameters:array of ParameterInfo:=propertyInfo.GetIndexParameters;
  Writeln(propertyInfo.Name,'|',parameters.Length,'|',parameters.GetType.FullName);
  foreach var p:ParameterInfo in parameters do
  begin
   Writeln(p.Name,'|',p.Position,'|',p.ParameterType.FullName,'|',p.ToString);
   Writeln(p);
   Writeln(p.GetType.FullName,'|',p.GetType.BaseType.FullName);
   var boxed:Object:=p;
   Writeln(boxed.GetType.FullName);
  end;
  if parameters.Length>0 then Writeln(parameters[0]=propertyInfo.GetIndexParameters[0]);
 end;
 var baseParameter:=typeof(Probe).GetProperty('Number').GetIndexParameters[0];
 var childParameter:=typeof(ChildProbe).GetProperty('Number').GetIndexParameters[0];
 Writeln(baseParameter=childParameter);
 var propertyInfo:=typeof(Probe).GetProperty('Number');
 var boxedProperty:Object:=propertyInfo;
 Writeln(propertyInfo.GetType.FullName,'|',boxedProperty.GetType.FullName,'|',propertyInfo.GetType.BaseType.FullName);
 var emptyFirst:=typeof(Probe).GetProperty('Plain').GetIndexParameters;
 var emptySecond:=typeof(Probe).GetProperty('Plain').GetIndexParameters;
 Writeln(emptyFirst=emptySecond);
end.
