uses MetricsABC;
type AvgAlias=MetricsABC.Averaging;
type NormalizationAlias=MetricsABC.MatrixNormalization;
function UseAverage(value:AvgAlias:=avWeighted):integer:=Ord(value);
begin
 Writeln(UseAverage(),'|',UseAverage(avMicro));
 var value:AvgAlias:=Averaging(42);var normalization:NormalizationAlias:=MatrixNormalization(17);
 Writeln(value.ToString('G'),'|',value.ToString('D'),'|',value.ToString('X'),'|',normalization);
 Writeln(typeof(AvgAlias).Name,'|',typeof(AvgAlias).Namespace,'|',typeof(NormalizationAlias).FullName);
 var values:=Arr(avMacro,avMicro,avWeighted);Writeln(values.JoinIntoString(','));
 Writeln((avMacro<avMicro),'|',(avWeighted>Averaging(42)),'|',(Averaging(42)=value),'|',Ord(Succ(avWeighted)),'|',Ord(Pred(avMacro)));
 var boxed:object:=value;Writeln(boxed.GetType.FullName,'|',value.GetHashCode(),'|',value.Equals(Averaging(42)),'|',AvgAlias(boxed));
 Writeln(Averaging&<integer>(0),'|',Averaging&<string,integer>(1),'|',MatrixNormalization&<NoSuchType>(1));
 var avMacro:=99;var Rows:=88;Writeln(avMacro,'|',Rows,'|',MetricsABC.avMacro,'|',MetricsABC.Rows);
end.