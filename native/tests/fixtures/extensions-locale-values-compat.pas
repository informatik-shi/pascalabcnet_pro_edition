program LocaleValuesCompatibility;
uses PABCExtensions;
var initialText := GetTranslation('начало!!start');
function ChangeLanguage:string;
begin
  __CONFIG__['locale']:='en';
  Result:='изменено!!changed';
end;
function UserLocale:string;
begin
  var GetCurrentLocale:()->string:=()->'user';
  Result:=GetCurrentLocale();
end;
begin
  Writeln(initialText);
  var current:()->string:=GetCurrentLocale;
  var translateText:string->string:=PABCExtensions.GetTranslation;
  __CONFIG__:=new Dictionary<string,Object>;
  Writeln(current(),'|',translateText('русский!!English'));
  Writeln(GetTranslation(ChangeLanguage));
  Writeln(current(),'|',translateText('русский!!English'));
  __CONFIG__['locale']:=42;
  Writeln(current()=nil,'|',translateText('русский!!English'));
  __CONFIG__['locale']:=true;
  Writeln(GetCurrentLocale=nil);
  __CONFIG__['locale']:='en';
  Writeln(PABCExtensions.GetCurrentLocale,'|',PABCSystem.GetTranslation('ru!!en'));
  var configCopy:=PABCSystem.__CONFIG__;
  configCopy['locale']:='ru';
  Writeln(current(),'|',UserLocale);
  __CONFIG__.Remove('locale');
  Writeln(current());
end.
