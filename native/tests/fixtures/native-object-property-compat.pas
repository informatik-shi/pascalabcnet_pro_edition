program NativeObjectProperties;
type
  IntList=List<integer>;
  PairType=(integer,string);
  Builder=System.Text.StringBuilder;
  Holder=class
    fValues:IntList;fPair:PairType;fText:Builder;
  public
    property Values:IntList read fValues write fValues;
    property PairValue:PairType read fPair write fPair;
    property TextValue:Builder read fText write fText;
  end;
begin
  var owner:=new Holder;owner.Values:=new IntList(Arr(1,2));
  var p:=typeof(Holder).GetProperty('Values');var readBack:=IntList(p.GetValue(owner));readBack.Add(3);
  Writeln(owner.Values.JoinToString(','),'|',readBack=owner.Values);
  p.SetValue(owner,new IntList(Arr(8,9)));Writeln(owner.Values.JoinToString(','));
  p.SetValue(owner,nil);Writeln(owner.Values=nil,'|',p.GetValue(owner)=nil);
  owner.PairValue:=(4,'word');var pairProperty:=typeof(Holder).GetProperty('PairValue');
  Writeln(PairType(pairProperty.GetValue(owner)));
  pairProperty.SetValue(owner,(5,'new'));Writeln(owner.PairValue);
  owner.TextValue:=new Builder('value');var textProperty:=typeof(Holder).GetProperty('TextValue');
  Builder(textProperty.GetValue(owner)).Append('!');Writeln(owner.TextValue.ToString);
end.
