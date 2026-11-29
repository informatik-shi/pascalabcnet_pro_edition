program EqualityMethodValues;
uses System,System.Collections.Generic;
begin
  var comparer:=EqualityComparer&<Object>.Default;
  var hash:Object->integer:=comparer.GetHashCode;
  var same:function(first,second:Object):boolean:=comparer.Equals;
  Writeln(hash(Object(smallint(1))),'|',same(Object(1),Object(1)),'|',same(Object(1),Object(int64(1))));
  var strings:=EqualityComparer&<string>.Default;
  var hashString:string->integer:=strings.GetHashCode;
  Writeln(hashString('hello'));
end.
