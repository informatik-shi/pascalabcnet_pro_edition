program SFCallableTypesCompatibility;
uses SF;
begin
  var f0i:FunI:=()->7; var f0r:SF.FunR:=()->1.5; var f0s:FunS:=()->'ok';
  var fii:FunII:=x->x+1; var fir:FunIR:=x->x/2; var fis:FunIS:=x->x.ToString;
  var fri:FunRI:=x->Round(x); var frr:FunRR:=x->x+0.5; var frs:FunRS:=x->x.ToString;
  var fsi:FunSI:=s->s.Length; var fsr:FunSR:=s->s.ToReal; var fss:FunSS:=s->s+'!';
  Writeln(f0i(),'|',f0r(),'|',f0s());
  Writeln(fii(4),'|',fir(5),'|',fis(9));
  Writeln(fri(2.2),'|',frr(2),'|',frs(2.5));
  Writeln(fsi('abc'),'|',fsr('3.25'),'|',fss('yes'));
  var p0:Pred:=()->True; var pi:SF.PredI:=x->x>0;
  var pr:PredR:=x->x>0.5; var ps:PredS:=s->s.Length>0;
  Writeln(p0(),'|',pi(1),'|',pr(0.75),'|',ps('x'));
  var a:Act:=()->Write('A');var ai:ProcI:=x->Write(x);
  var ar:SF.ProcR:=x->Write(x);var ast:ProcS:=s->Write(s);
  a();ai(2);ar(3.5);ast('Z');Writeln;
  var n:int:=11;var flag:bool:=False;var big:bi:=BigInteger.Parse('99999999999999999999');
  Writeln(n,'|',flag,'|',big);
  var keys:=new HS<string>;keys.Add('same');keys.Add('same');Writeln(keys.Count);
end.
