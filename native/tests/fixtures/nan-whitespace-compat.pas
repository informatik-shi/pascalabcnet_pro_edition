program NaNWhitespaceParsing;
begin
  foreach var text in new string[7]('NaN',ChrUnicode(160)+'NaN'+ChrUnicode(160),'NaN'+ChrUnicode(0),' NaN ',ChrUnicode(0)+'NaN','NAN','nan') do begin
    var small:single:=1;var wide:real:=1;
    Writeln(TryStrToSingle(text,small),'|',small.ToString,'|',TryStrToReal(text,wide),'|',wide.ToString);
  end;
end.