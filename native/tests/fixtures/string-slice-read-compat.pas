program StringSliceRead;
var text:string;calls:integer;
function Change:integer;
begin
  Inc(calls);text:='UVWXYZ';Result:=2;
end;
begin
  text:='abcdef';calls:=0;
  Writeln(text.SystemSlice(0,Change(),5),'|',text,'|',calls);
  Writeln('abcdef'.SystemSlice(0,2,6,2));
  Writeln('abcdef'.SystemSlice0(0,5,-1,-2));
  Writeln('abcdef'.SystemSlice(3,0,0));
  Writeln('abcdef'.SystemSlice0(3,0,0,-1));
  var values:=new string[2]('abcdef','UVWXYZ');
  Writeln(values[0].SystemSlice(0,2,5),'|',values[0]);
  Writeln('<','abcdef'.SystemSlice(0,4,2),'>');
end.
