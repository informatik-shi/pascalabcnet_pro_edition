program SafeFormatCompatibility;
begin
  var values:=new Object[4](42,'abc',true,nil);
  foreach var locale in Arr('ru','en') do begin
    __CONFIG__['locale']:=locale;
    foreach var message in Arr('Число {0:D4}!!Number {0:D4}',
      '[{1,5}] {2} [{3}]','ошибка {9}!!bad {9}',
      'пусто {!!empty {','{{{0}}}','до {0} после {9}!!before {0} after {9}',
      'ru!!!!last','без параметров!!without args') do Writeln('[',FormatSafe(message,values),']');
  end;
  var emptyArgs:array of Object:=nil;
  Writeln('[',PABCSystem.FormatSafe('nil {0}',emptyArgs),']');
  Writeln('[',FormatSafe('',values),']');
  Writeln('[',FormatSafe('normal',new Object[0]),']');
end.
