uses MetricsABC, LinearAlgebraML;
type Metric=(Vector,Vector)->real;
function Eval(f:Metric;a,b:Vector):real:=f(a,b);
begin
  var a:=new Vector(Arr(1.0,2.0,3.0,4.0));var b:=new Vector(Arr(2.0,2.0,1.0,5.0));
  Writeln(Metrics.MSE(a,b).ToString('G17'),'|',Metrics.RMSE(a,b).ToString('G17'),'|',Metrics.MAE(a,b).ToString('G17'));
  var saved:Metric:=Metrics.MSE;Writeln(saved(a,b).ToString('G17'),'|',Eval(Metrics.MAE,a,b).ToString('G17'));
  Writeln(MetricsABC.Metrics.RMSE(a,b).ToString('G17'),'|',a,'|',b);
  Writeln(Metrics.MSE(a,a),'|',Metrics.RMSE(a,a),'|',Metrics.MAE(a,a));
  Writeln(Metrics.MSE(Arr(1.0,2.0),Arr(2.0,2.0)),'|',Metrics.MAE(Arr(1,2),Arr(2,2)));
  var huge:=new Vector(Arr(1e308,1e308));var negative:=new Vector(Arr(-1e308,-1e308));
  Writeln(Metrics.MSE(huge,negative),'|',Metrics.RMSE(huge,negative),'|',Metrics.MAE(huge,negative));
end.
