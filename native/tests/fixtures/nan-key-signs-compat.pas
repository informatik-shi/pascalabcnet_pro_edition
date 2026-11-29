program NanKeySigns;
uses System,System.Collections.Generic;
begin
  var number:=Single.Parse('NaN');var opposite:=-number;
  Writeln(EqualityComparer&<single>.Default.Equals(number,opposite),'|',EqualityComparer&<single>.Default.GetHashCode(number),'|',EqualityComparer&<single>.Default.GetHashCode(opposite));
  var singleSet:=new HashSet<single>(Arr(number,opposite));var singleObjects:=new HashSet<Object>(Arr&<Object>(number,opposite));Writeln(singleSet.Count,'|',singleObjects.Count);
  var realNumber:=StrToReal('NaN');var realSet:=new HashSet<real>(Arr(realNumber,-realNumber));var realObjects:=new HashSet<Object>(Arr&<Object>(realNumber,-realNumber));Writeln(realSet.Count,'|',realObjects.Count);
end.
