program TupleHashMatrix;
uses System,System.Collections.Generic;
procedure Show(value:Object);begin Writeln(EqualityComparer&<Object>.Default.GetHashCode(value));end;
begin
  foreach var number in new integer[6](0,1,-1,2147483647,-2147483648,123456789) do begin
    Show((number,2));Show((number,2,3));Show((number,2,3,4));
    Show((number,2,3,4,5));Show((number,2,3,4,5,6));Show((number,2,3,4,5,6,7));
  end;
end.
