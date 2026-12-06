uses MetricsABC;
type Averaging=integer;
type FloatAlias=real;type FlagAlias=boolean;type LetterAlias=char;
type Box=class
 Averaging:integer;
 Rows:integer;
 constructor Create;
 begin Averaging:=17;Rows:=18;end;
end;
begin
 Writeln(Averaging(9.7),'|',MetricsABC.Averaging.avMacro,'|',MetricsABC.MatrixNormalization.All);
 Writeln(FloatAlias(1),'|',FlagAlias(true),'|',LetterAlias(65));
 var MetricsABC:=new Box;Writeln(MetricsABC.Averaging,'|',MetricsABC.Rows);
 Writeln(typeof(MatrixNormalization).Name,'|',typeof(MatrixNormalization).FullName,'|',typeof(MatrixNormalization).IsEnum);
end.