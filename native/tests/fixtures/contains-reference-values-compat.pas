program ContainsReferenceFunctionValues;
var calls:=0;
function InputType:System.Type;begin calls+=1;Result:=typeof(BigInteger);end;
begin
  var checkType:System.Type->boolean:=ContainsReferenceTypes;
  Writeln(checkType(InputType),'|',calls);
  Writeln(PABCExtensions.ContainsReferenceTypes(typeof(string)));
end.