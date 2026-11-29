program ScalarToStringCompatibility;
var number:=1;
function ChangeFormat:string;
begin number:=42;Result:='D3';end;
begin
  var formatInfo:=NumberFormat('::','_');
  Writeln(number.ToString(ChangeFormat),'|',number);
  var signedValue:integer:=-42;
  Writeln(signedValue.ToString('D5'),'|',signedValue.ToString('X8'));
  var amount:real:=1234.5;
  Writeln(amount.ToString('F2',formatInfo),'|',amount.ToString('N1',formatInfo));
  Writeln(true.ToString(formatInfo),'|',char('x').ToString(formatInfo));
  var text:='abc';Writeln(text.ToString,'|',text.ToString(formatInfo));
  Writeln(signedValue.ToString(nil));
end.
