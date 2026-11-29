program ContainsReferenceTypesCompatibility;
uses PABCExtensions;
type PlainRecord=record n:integer;x:real;end;
TextRecord=record text:string;end;
NestedRecord=record plain:PlainRecord;more:int64;end;
MixedRecord=record item:TextRecord;end;
StaticArray=array[1..3] of integer;
SmallString=string[5];
SampleClass=class end;
EmptyRecord=record end;
PrivateRecord=record private hidden:string;public n:integer;end;

Color=(Red,Green);
FixedRecord=record data:StaticArray;end;
procedure Check(t:System.Type);begin Writeln(ContainsReferenceTypes(t));end;
begin
  Check(typeof(integer));Check(typeof(real));Check(typeof(boolean));Check(typeof(char));
  Check(typeof(BigInteger));Check(typeof(decimal));Check(typeof(string));Check(typeof(Object));
  Check(typeof(PlainRecord));Check(typeof(TextRecord));Check(typeof(NestedRecord));Check(typeof(MixedRecord));
  Check(typeof(StaticArray));Check(typeof(SmallString));Check(typeof(SampleClass));
  Check(typeof(DateTime));Check(typeof(System.TimeSpan));Check(typeof(System.Guid));Check(typeof(Complex));
  Check(typeof(EmptyRecord));Check(typeof(PrivateRecord));
  Check(typeof(Color));Check(typeof(FixedRecord));
  Writeln(PABCExtensions.ContainsReferenceTypes(typeof(integer)));
end.