uses MLUtilsABC;
begin
  var classes:=Arr('keep');var empty:=new string[0];var missing:string:=nil;var emptyInts:=new integer[0];
  try EncodeLabels(nil);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try EncodeLabels(Arr('aa',missing),classes);except on e:System.Exception do Writeln(e.GetType.Name,'|',classes);end;
  try TransformLabels(empty,nil);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try TransformLabelsInt(emptyInts,nil);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try TransformLabels(Arr('unknown'),classes);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try TransformLabelsInt(Arr(7),Arr(1));except on e:System.Exception do Writeln(e.GetType.Name);end;
  try DecodeLabels(nil,classes);except on e:System.Exception do Writeln(e.GetType.Name);end;
  Writeln(DecodeLabels(emptyInts,nil).Length);
  try DecodeLabels(Arr(-1),nil);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try DecodeLabels(Arr(-1),classes);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try UniqueLabels(nil);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try TransformLabels(empty,Arr(missing));except on e:System.Exception do Writeln(e.GetType.Name);end;
  try TransformLabels(nil,nil);except on e:System.Exception do Writeln(e.GetType.Name);end;
end.
