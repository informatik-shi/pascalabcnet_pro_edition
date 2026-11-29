program StringSliceAssignmentReceivers;
var text:='abcdef';
var values:=new string[1]('abcdef');var indices:=0;
function ChangeRight:string;begin text:='123456';Result:='XYZ';end;
function Index:integer;begin indices+=1;Result:=0;end;
function ReplaceArray:string;begin values:=new string[1]('newnew');Result:='XYZ';end;
function ChangeFrom:integer;begin text:='uvwxyz';Result:=1;end;
begin
  text.SystemSliceAssignment(ChangeRight,0,2,5);Writeln(text);
  var previous:=values;values[Index].SystemSliceAssignment(ReplaceArray,0,2,5);Writeln(previous[0],'|',values[0],'|',indices);
  text:='abcdef';text.SystemSliceAssignment(text,3,0,0,-1);Writeln(text);
  text:='abcdef';text.SystemSliceAssignment(text,0,ChangeFrom,7);Writeln(text);
  text:='';text.SystemSliceAssignment('',3,0,0);Writeln('<',text,'>');
  text:='abcdef';text.SystemSliceAssignment('X',0,2,5,2147483647);Writeln(text);
end.