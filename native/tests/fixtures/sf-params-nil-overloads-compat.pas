function Pick(params values:array of string):string;
begin if values=nil then Result:='nil-array' else Result:='strings-'+values.Length;end;
function Pick(value:object):string:='object';
begin
 Writeln(Pick(nil));var missing:array of string;Writeln(Pick(missing));Writeln(Pick('aa','bb'));
end.
