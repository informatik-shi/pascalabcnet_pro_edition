uses LinearAlgebraML;begin foreach var locale in Arr('ru','en') do begin __CONFIG__['locale']:=locale;var value:=new Matrix(2,2);var empty:=new Matrix(0,2);var zeroCols:=new Matrix(2,0);var missingSequence:sequence of integer;var missingIndices:array of integer;
try value.Cols(missingIndices);except on e:Exception do Writeln('value.Cols(missingIndices)|',e.GetType.Name,'|',e.Message);end;
try value.TakeRows(nil);except on e:Exception do Writeln('value.TakeRows(nil)|',e.GetType.Name,'|',e.Message);end;
try value.TakeRows(missingSequence);except on e:Exception do Writeln('value.TakeRows(missingSequence)|',e.GetType.Name,'|',e.Message);end;
try empty.TakeRows(new integer[0]);except on e:Exception do Writeln('empty.TakeRows(new integer[0])|',e.GetType.Name,'|',e.Message);end;
try empty.TakeRows(Arr(0));except on e:Exception do Writeln('empty.TakeRows(Arr(0))|',e.GetType.Name,'|',e.Message);end;
try zeroCols.TakeRows(Arr(-1));except on e:Exception do Writeln('zeroCols.TakeRows(Arr(-1))|',e.GetType.Name,'|',e.Message);end;
try value.TakeRows(Arr(0,2));except on e:Exception do Writeln('value.TakeRows(Arr(0,2))|',e.GetType.Name,'|',e.Message);end;
try value.Cols(-1);except on e:Exception do Writeln('value.Cols(-1)|',e.GetType.Name,'|',e.Message);end;
try value.Cols(0,2);except on e:Exception do Writeln('value.Cols(0,2)|',e.GetType.Name,'|',e.Message);end;
end;end.
