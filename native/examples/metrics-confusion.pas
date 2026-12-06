uses MetricsABC;
begin
  var actual:=Arr(0,0,1,1,1);
  var predicted:=Arr(0,1,1,1,0);
  var cm:=new ConfusionMatrix(actual,predicted,Arr('Нет','Да'));
  Writeln('TP=',cm.TP,' FP=',cm.FP,' FN=',cm.FN,' TN=',cm.TN);
  Writeln('Accuracy=',cm.Accuracy.ToString('G17'));
  cm.Println(MatrixNormalization.Rows,true);
end.
