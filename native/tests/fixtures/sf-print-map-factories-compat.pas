program SFPrintMapFactoriesReference;
uses SF;
type Own=class function PL(x:integer):integer:=x+70;end;
function Source:sequence of integer;begin Write('S');Result:=Seq(1,2);end;
function Factory:integer->integer;begin Write('F');Result:=x->x*10;end;
begin
  var instance:=new Own;Writeln(instance.PL(2));
  var returned:=Source.PL(Factory);Writeln('return:',returned.JtS(','));
  returned:=Source.PrintLines(Factory);Writeln('return:',returned.JtS(','));
end.