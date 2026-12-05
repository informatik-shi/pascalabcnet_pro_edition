uses MLUtilsABC;
begin
  var classes:array of string;
  var codes:=EncodeLabels(Arr('кот','пёс','кот'),classes);
  Writeln('Классы: ',classes);
  Writeln('Коды: ',codes);
  Writeln('Обратно: ',DecodeLabels(codes,classes));
  var supplied:boolean;
  Writeln('Фиксированный seed: ',ResolveRandomSeed(42,supplied));
end.
