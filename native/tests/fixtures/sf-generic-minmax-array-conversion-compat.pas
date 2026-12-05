program GenericMinArrayConversionReference;
uses SF,System;
begin
  var values:=Arr('bb','aa');var result:=Min&<Object>(values);Writeln(result.GetType.Name,'|',result);Pr(values);Writeln('|');
end.