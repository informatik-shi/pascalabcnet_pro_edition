uses MetricsABC;
begin
 var y:=Arr(20,10,20,30,30,30);var p:=Arr(10,10,20,30,10,30);
 var cm:=new ConfusionMatrix(y,p);
 Writeln(cm.ClassCount,'|',cm.Labels.JoinIntoString(','));
 for var c:=0 to cm.ClassCount-1 do Writeln(cm.GetLabel(c),'|',cm.GetIndex(cm.GetLabel(c)),'|',cm.GetClassDisplayName(c),'|',cm.TPForClass(c),'|',cm.FPForClass(c),'|',cm.FNForClass(c),'|',cm.PrecisionForClass(c).ToString('G17'),'|',cm.RecallForClass(c).ToString('G17'),'|',cm.F1ForClass(c).ToString('G17'));
 Writeln(cm.Accuracy.ToString('G17'));
 var matrix:=cm.Matrix;matrix[0,0]:=99;Writeln(cm.Matrix[0,0],'|',matrix[0,0]);
 var labels:=cm.Labels;labels[0]:=777;Writeln(cm.Labels.JoinIntoString(','),'|',cm.GetLabel(0),'|',cm.GetIndex(10),'|',cm.GetClassDisplayName(0));
 var names:=Arr('first','second','third');var named:=new MetricsABC.ConfusionMatrix(y,p,names);names[0]:='changed';Writeln(named.GetClassDisplayName(0),'|',names[0]);
 var saved:integer->integer:=named.GetIndex;Writeln(saved(30));
 var binary:=new ConfusionMatrix(Arr(-7,-7,42,42,42),Arr(-7,42,42,42,-7));
 Writeln(binary.TP,'|',binary.FP,'|',binary.FN,'|',binary.TN,'|',binary.Accuracy.ToString('G17'),'|',binary.Precision.ToString('G17'),'|',binary.Recall.ToString('G17'),'|',binary.F1.ToString('G17'),'|',binary.Specificity.ToString('G17'),'|',binary.BalancedAccuracy.ToString('G17'));
end.