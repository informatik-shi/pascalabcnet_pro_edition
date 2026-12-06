uses LinearAlgebraML;
begin
 Vector.DefaultStringFormat:='G17';
 var empty:=new Matrix(0,0);var e:=empty.EigenSymmetric;Writeln(e.Item1,'|',e.Item2);
 var diagonal:=new Matrix(3,3);diagonal[0,0]:=2;diagonal[1,1]:=5;diagonal[2,2]:=-1;
 var d:=diagonal.EigenSymmetric();Writeln(d.Item1,'|',d.Item2);
 var pair:=new Matrix(2,2);pair[0,0]:=2;pair[0,1]:=1;pair[1,0]:=1;pair[1,1]:=2;
 var first:=pair.EigenSymmetric;Writeln(first.Item1,'|',first.Item2);Writeln(pair);
 var saved:(real,integer)->(Vector,Matrix):=pair.EigenSymmetric;var next:=saved(1e-12,2);Writeln(next.Item1,'|',next.Item2);
 var third:=new Matrix(3,3);third[0,0]:=4;third[0,1]:=1;third[0,2]:=1;third[1,0]:=1;third[1,1]:=3;third[2,0]:=1;third[2,2]:=2;
 var result:=third.EigenSymmetric;Writeln(result.Item1,'|',result.Item2);Writeln(third);
 var copy:=third.EigenSymmetric(1e-10);copy.Item1[0]:=99;copy.Item2[0,0]:=99;Writeln(third,'|',result.Item1);
end.
