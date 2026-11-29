program AssociationMethodValuesCompatibility;
uses Collections;
begin
 var values:=new AssocArray<integer,string>;
 values[7]:='seven';values[8]:='eight';
 var textValue:()->string:=values.ToString;
 var printValue:()->():=values.Print;
 var printlnValue:()->():=values.Println;
 Writeln(textValue());
 printValue();Write('|');printlnValue();
 values[7]:='changed';Writeln(textValue());
 Writeln('<end>');
end.
