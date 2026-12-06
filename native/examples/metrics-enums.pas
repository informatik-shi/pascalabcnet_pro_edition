uses MetricsABC;
begin
 var average:Averaging:=avWeighted;
 var normalization:MatrixNormalization:=Rows;
 Writeln(average,'|',Ord(average));
 Writeln(normalization,'|',typeof(MatrixNormalization).FullName);
end.