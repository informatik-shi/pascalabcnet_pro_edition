program ScalarReceiverCompatibility;
type ItemBox=class
public
  n:integer;
  function GetNumber:integer;begin Writeln('getter');Result:=n;end;
  property Number:integer read GetNumber;
end;
var values:=new integer[1](7);
var indexCalls:=0;
var box:=new ItemBox;
function ReadIndex:integer;begin indexCalls+=1;Result:=0;end;
function ChangeElement:string;begin values[0]:=19;Result:='D3';end;
function ReplaceArray:string;begin values:=new integer[1](99);Result:='D3';end;
function ChangeBox:string;begin box.n:=42;Result:='D3';end;
begin
  Writeln(values[ReadIndex].ToString(ChangeElement),'|',indexCalls);
  Writeln(values[ReadIndex].ToString(ReplaceArray),'|',indexCalls,'|',values[0]);
  box.n:=1;Writeln(box.n.ToString(ChangeBox));
  box.n:=1;Writeln(box.Number.ToString(ChangeBox));
end.
