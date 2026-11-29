program WriteElementsCompatibility;
var calls:integer;
function Visit(value:integer):integer;
begin
  Inc(calls);Writeln('visit|',value,'|',FileExists('write-elements-lazy.bin'));Result:=value*10;
end;
begin
  WriteElements('write-elements-int.bin',Seq(1,2,3));
  var data:=OpenFileInteger('write-elements-int.bin');Writeln(data.Read3);data.Close;
  WriteElements&<real>('write-elements-real.bin',Seq(1.5,-2.25));
  var reals:=OpenFileReal('write-elements-real.bin');Writeln(reals.Read2);reals.Close;
  PABCExtensions.WriteElements('write-elements-int.bin',new integer[0]);
  data:=OpenFileInteger('write-elements-int.bin');Writeln(FileSize(data));data.Close;
  calls:=0;var lazy:=Seq(2,4,6).Select(Visit);Writeln('before|',calls);
  WriteElements('write-elements-lazy.bin',lazy);Writeln('after|',calls);
  data:=OpenFileInteger('write-elements-lazy.bin');Writeln(data.Read3);data.Close;
  WriteElements('write-elements-list.bin',new List<integer>(Arr(7,8)));
  data:=OpenFileInteger('write-elements-list.bin');Writeln(data.Read2);data.Close;
  WriteElements('write-elements-chars.bin','abc');
  var chars:=OpenFile&<char>('write-elements-chars.bin');Writeln(chars.Read3);chars.Close;
end.
