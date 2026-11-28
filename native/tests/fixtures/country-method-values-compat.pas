program CountryMethodValuesCompatibility;
uses Countries,System;
type Derived=class(Country)end;
begin
 var instance:=new Derived('A','B',17,'C');
 var equalsValue:(Object)->boolean:=instance.Equals;
 var hashValue:()->integer:=instance.GetHashCode;
 Writeln(equalsValue(instance),'|',equalsValue(new Country('A','B',17,'C')),'|',equalsValue(nil));
 Writeln(hashValue()=instance.GetHashCode);
 var sameEquals:(Object)->boolean:=instance.Equals;
 var sameHash:()->integer:=instance.GetHashCode;
 Writeln(equalsValue=sameEquals,'|',sameHash()=hashValue());
 var other:=new Derived('A','B',17,'C');
 var otherEquals:(Object)->boolean:=other.Equals;
 Writeln(equalsValue=otherEquals);
 var alias:=equalsValue;
 var inferred:=instance.Equals;
 Writeln(alias=equalsValue,'|',inferred(instance));
 instance:=nil;
 Writeln(equalsValue(other),'|',hashValue()=hashValue());
end.
