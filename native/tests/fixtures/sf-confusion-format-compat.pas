uses MetricsABC;
begin
 var cm:=new ConfusionMatrix(Arr(0,0,1,1,2),Arr(0,1,1,2,2),Arr&<string>('ёж','A','я'));
 foreach var norm in Arr(MatrixNormalization.None,Rows,All,MatrixNormalization(42)) do
  foreach var sorted in Arr(false,true) do begin
   Writeln(norm,'|',sorted);
   Writeln(cm.ToString(norm,sorted));Writeln('---');
  end;
 Writeln(cm.ToString=cm.ToString(MatrixNormalization.None,false));
 var value:object:=cm;Writeln(value.ToString=cm.ToString);
 var noNames:=new ConfusionMatrix(Arr(0,1),Arr(0,1),nil);Writeln(noNames.GetClassDisplayName(0),'|',noNames.GetClassDisplayName(1));
 var nilNames:=new string[2];var emptyNames:=new ConfusionMatrix(Arr(0,1),Arr(0,1),nilNames);
 Writeln(emptyNames.ToString);
end.