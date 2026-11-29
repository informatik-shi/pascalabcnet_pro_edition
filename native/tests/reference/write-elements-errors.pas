program WriteElementsErrors;
type Bounds=array[1..2] of integer;Entry=record data:Bounds;end;
var calls:integer;
function Visit(value:Entry):Entry;
begin Inc(calls);Result:=value;end;
begin
  var missing:sequence of integer:=nil;
  try
    WriteElements&<integer>('write-elements-nil.bin',missing);
  except
    on e:Exception do Writeln(e.GetType.Name,'|',FileExists('write-elements-nil.bin'));
  end;
  var row:Entry;calls:=0;
  try
    WriteElements&<Entry>('write-elements-reference.bin',Seq(row).Select(Visit));
  except
    on e:Exception do Writeln(e.GetType.Name,'|',FileExists('write-elements-reference.bin'),'|',calls);
  end;
end.
