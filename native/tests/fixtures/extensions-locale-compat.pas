program ExtensionsLocaleCompatibility;
uses PABCExtensions;
begin
 __CONFIG__.Remove('locale');Writeln(GetCurrentLocale);
 foreach var message in Arr('plain','ru!!en','!!en!!third','ru!!!!last','ru!!','') do Writeln('[',GetTranslation(message),']');
 __CONFIG__['locale']:='en';Writeln(GetCurrentLocale);
 foreach var message in Arr('plain','ru!!en','!!en!!third','ru!!!!last','ru!!','') do Writeln('[',GetTranslation(message),']');
 __CONFIG__['locale']:='EN';Writeln(GetCurrentLocale,'|',GetTranslation('ru!!en'));
 __CONFIG__['locale']:=nil;Writeln(GetCurrentLocale=nil,'|',GetTranslation('ru!!en'));
 __CONFIG__.Remove('locale');Writeln(GetCurrentLocale);
end.
