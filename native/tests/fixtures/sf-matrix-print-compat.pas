uses LinearAlgebraML;
begin
 var m:=new Matrix(1,2);m[0,0]:=1.25;m[0,1]:=-2.5;
 Write('A|');m.Print;Write('|B');m.Println;Writeln('|C');
 PrintMatrixWithFormat:=False;PrintDelimDefault:=';';
 Write('D|');m.Print;Write('|E');m.Println;Writeln('|F');
 var saved:()->():=m.Print;var line:()->():=m.Println;m[0,0]:=9;saved();line();
 var empty:=new Matrix(0,2);Write('G|');empty.Print;Write('|H');empty.Println;Writeln('|I');
 var zeroCols:=new Matrix(2,0);Write('J|');zeroCols.Print;Write('|K');zeroCols.Println;Writeln('|L');
end.
