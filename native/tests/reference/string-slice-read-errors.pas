program StringSliceReadErrors;
begin
  foreach var locale in new string[2]('ru','en') do begin
    __CONFIG__['locale']:=locale;
    for var i:=0 to 5 do
      try
        var text:='abcdef';
        case i of
          0:begin text:=nil;Writeln(text.SystemSlice(0,0,0,0));end;
          1:Writeln(text.SystemSlice(0,0,0,0));
          2:Writeln(text.SystemSlice(0,0,5));
          3:Writeln(text.SystemSlice(0,2,9));
          4:Writeln(text.SystemSlice(4,0,0));
          5:Writeln(text.SystemSlice(4,1,9,2));
        end;
      except
        on e:Exception do Writeln(locale,'|',i,'|',e.GetType.Name,'|',e.Message);
      end;
  end;
end.
