program CollectionObjectProperties;
type
  IHash=HashSet<integer>;IDict=Dictionary<string,integer>;IOrdered=SortedSet<integer>;
  Holder=class
    fHash:IHash;fDict:IDict;fOrdered:IOrdered;
  public
    property HashValue:IHash read fHash write fHash;
    property DictValue:IDict read fDict write fDict;
    property OrderedValue:IOrdered read fOrdered write fOrdered;
  end;
begin
  var owner:=new Holder;owner.HashValue:=new IHash;owner.DictValue:=new IDict;owner.OrderedValue:=new IOrdered;
  var hashProperty:=typeof(Holder).GetProperty('HashValue');IHash(hashProperty.GetValue(owner)).Add(8);Writeln(owner.HashValue.Contains(8));
  hashProperty.SetValue(owner,nil);Writeln(owner.HashValue=nil,'|',hashProperty.GetValue(owner)=nil);
  var dictProperty:=typeof(Holder).GetProperty('DictValue');IDict(dictProperty.GetValue(owner)).Add('key',9);Writeln(owner.DictValue['key']);
  var orderedProperty:=typeof(Holder).GetProperty('OrderedValue');IOrdered(orderedProperty.GetValue(owner)).Add(10);Writeln(owner.OrderedValue.Contains(10));
  orderedProperty.SetValue(owner,new IOrdered);Writeln(owner.OrderedValue.Count);
end.
