program ScalarMethodReceivers;
var values:=new integer[2](12,34);
function ReadIndex:integer;begin Writeln('index');Result:=0;end;
function MakeFormat(n:integer):string->string;
begin Result:=n.ToString;n:=999;end;
begin
  var first:string->string:=values[ReadIndex].ToString;values[0]:=99;Writeln(first('D3'));
  var a:=MakeFormat(7);var b:=MakeFormat(8);Writeln(a('D3'),'|',b('D3'),'|',a('X2'));
  var letter:char:='A';var showLetter:()->string:=letter.ToString;letter:='Z';Writeln(showLetter());
  var value:real:=0.1;var showReal:string->string:=value.ToString;value:=2;Writeln(showReal('R'));
end.