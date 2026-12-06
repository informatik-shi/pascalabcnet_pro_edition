type Show=procedure(params values:array of string);
procedure Strings(params values:array of string);
begin
 Writeln(values=nil);if values<>nil then Writeln(values.Length,'|',values[0]=nil);
end;
procedure Objects(params values:array of object);
begin
 Writeln(values=nil);if values<>nil then Writeln(values.Length,'|',values[0]=nil);
end;
procedure Arrays(params values:array of array of integer);
begin
 Writeln(values=nil);if values<>nil then Writeln(values.Length,'|',values[0]=nil);
end;
begin Strings(nil);Objects(nil);Arrays(nil);var saved:Show:=Strings;saved(nil);var missing:array of string;Strings(missing);end.
