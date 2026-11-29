begin
 var b:array of byte:=nil;var i:array of integer:=nil;var l:array of int64:=nil;var u:array of uint64:=nil;
 try Writeln(b+Arr(1));except on e:Exception do Writeln('byte|',e.GetType.Name);end;
 try Writeln(Arr(byte(1))+i);except on e:Exception do Writeln('int|',e.GetType.Name);end;
 try Writeln(l+Arr(1));except on e:Exception do Writeln('long|',e.GetType.Name);end;
 try Writeln(u+Arr(-1));except on e:Exception do Writeln('unsigned-negative|',e.GetType.Name);end;
 try Writeln(u+Arr(1));except on e:Exception do Writeln('unsigned|',e.GetType.Name);end;
 try Writeln(Arr(uint64(1))+i);except on e:Exception do Writeln('unsigned-int|',e.GetType.Name);end;
end.