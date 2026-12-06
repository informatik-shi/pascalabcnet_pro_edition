uses MetricsABC, LinearAlgebraML;
type CurvePair=(Vector,Vector);
begin
 Vector.DefaultStringFormat:='G17';
 var truth:=new Vector(Arr(0.0,0.0,1.0,1.0));var probability:=new Vector(Arr(0.1,0.4,0.35,0.8));
 var curve:=Metrics.ROC(truth,probability);Writeln(curve.Item1,'|',curve.Item2,'|',Metrics.AUC(truth,probability).ToString('G17'));
 var saved:(Vector,Vector)->CurvePair:=MetricsABC.Metrics.ROC;var next:=saved(truth,probability);curve.Item1[0]:=99;
 Writeln(next.Item1,'|',next.Item2,'|',truth,'|',probability);
 foreach var p in Arr(Arr(0.5,0.5,0.5,0.5),Arr(0.0,0.0,1.0,1.0),Arr(1.0,1.0,0.0,0.0)) do begin
  var result:=Metrics.ROC(truth,new Vector(p));Writeln(result.Item1,'|',result.Item2,'|',Metrics.AUC(truth,new Vector(p)).ToString('G17'));
 end;
 Writeln(Metrics.ROC(Arr(0,1),Arr(0.0,1.0)).Item1,'|',Metrics.AUC(Arr(0,1),Arr(0.0,1.0)));
end.
