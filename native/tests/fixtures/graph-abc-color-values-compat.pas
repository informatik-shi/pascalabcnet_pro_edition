uses GraphABC;
type Paint=GraphABC.Color;
begin
  var a:=RGB(1,2,3);var b:=a;a:=ARGB(4,5,6,7);Writeln(a,'|',b);
  var toArgb:()->integer:=b.ToArgb;b:=RGB(8,9,10);Writeln(toArgb(),'|',b.ToArgb);
  var rgba:(byte,byte,byte,byte)->Paint:=GraphABC.ARGB;
  var red:Paint->integer:=GraphABC.GetRed;var alpha:Paint->integer:=GraphABC.GetAlpha;
  a:=rgba(11,12,13,14);Writeln(red(a),'|',alpha(a),'|',a.Name);
  var empty:Paint;var boxed:object:=a;Writeln(boxed,'|',empty=ARGB(0,0,0,0));
  var random:()->Paint:=GraphABC.clRandom;Randomize(123);Writeln(random());
  var Color:=17;a:=GraphABC.RGB(3,4,5);Writeln(Color,'|',a);
end.
