uses MetricsABC;
begin
 var actual:=Arr(0,0,1,1);var predicted:=Arr(0,1,0,1);
 Writeln('Accuracy: ',Metrics.Accuracy(actual,predicted));
 Writeln('Precision: ',Metrics.Precision(actual,predicted));
 Writeln('Recall: ',Metrics.Recall(actual,predicted));
 Writeln('F1: ',Metrics.F1(actual,predicted));
 Writeln('Specificity: ',Metrics.Specificity(actual,predicted));
 Writeln('BalancedAccuracy: ',Metrics.BalancedAccuracy(actual,predicted));
end.