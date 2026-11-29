program ArrInferenceErrors;
type FixedValues=array[1..2] of integer;
begin
 var arrayValue:array of integer:=nil;
 var sequenceValue:sequence of integer:=nil;
 try Writeln(Arr(arrayValue));except on e:Exception do Writeln(e.GetType.Name);end;
 try Writeln(Arr(sequenceValue));except on e:Exception do Writeln(e.GetType.Name);end;
 try Writeln(Arr(default(FixedValues)));except on e:Exception do Writeln(e.GetType.Name);end;
end.
