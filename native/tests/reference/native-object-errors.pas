program NativeObjectErrors;
type IntList=List<integer>;RealList=List<real>;PairA=(integer,string);PairB=(integer,integer);Builder=System.Text.StringBuilder;
begin
  try var value:Object:=new IntList;var wrong:=RealList(value);
  except on e:Exception do Writeln(e.GetType.Name);end;
  try var pair:PairA:=(1,'text');var value:Object:=pair;var wrong:=PairB(value);
  except on e:Exception do Writeln(e.GetType.Name);end;
  try var value:Object:=1;var wrong:=Builder(value);
  except on e:Exception do Writeln(e.GetType.Name);end;
  try var value:Object:=nil;var missing:=IntList(value);missing.Add(1);
  except on e:Exception do Writeln(e.GetType.Name);end;
end.
