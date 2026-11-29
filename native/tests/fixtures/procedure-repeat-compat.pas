program ProcedureRepeat;
var calls:integer;
function GetCount:integer;begin Write('N');Result:=2;end;
function GetAction:procedure;begin Write('P');Result:=()->begin calls+=1;end;end;
function MakeAction(count:integer):procedure;begin Result:=GetAction()*count;end;
begin
 var action:procedure:=()->begin calls+=1;end;
 var repeatAction:=action*3;action:=nil;repeatAction();Writeln(calls);
 var count:=2;var addTen:procedure:=()->begin calls+=10;end;var otherAction:=count*addTen;count:=0;otherAction();Writeln(calls);
 var emptyAction:procedure:=nil;var zeroAction:=emptyAction*0;zeroAction();var negativeAction:=(-2)*emptyAction;negativeAction();Writeln(calls);
 var rightAction:=GetAction()*GetCount();Write('|');rightAction();Writeln('|',calls);
 var leftAction:=GetCount()*GetAction();Write('|');leftAction();Writeln('|',calls);
 var wide:int64:=4294967297;var tinyAction:=GetAction()*wide;Write('|');tinyAction();Writeln('|',calls);
 var firstAction:=MakeAction(2);var secondAction:=MakeAction(3);Write('|');firstAction();secondAction();Writeln('|',calls);
end.