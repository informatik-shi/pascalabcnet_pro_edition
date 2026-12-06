uses MetricsABC;
type AvgAlias=Averaging;
begin
 Writeln(Ord(avMacro),'|',Ord(avMicro),'|',Ord(avWeighted));
 Writeln(avMacro,'|',MetricsABC.avMicro,'|',Averaging.avWeighted,'|',MetricsABC.Averaging.avMacro);
 var a:Averaging:=avMacro;Writeln(Succ(a),'|',Pred(avWeighted));
 Writeln(Ord(Averaging(42)),'|',Averaging(42));
 Writeln(typeof(Averaging).Name,'|',typeof(Averaging).FullName,'|',typeof(Averaging).IsEnum);
 Writeln(Ord(MatrixNormalization.None),'|',Rows,'|',All,'|',MetricsABC.MatrixNormalization.All);
end.