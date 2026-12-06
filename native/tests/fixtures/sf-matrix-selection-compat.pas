uses LinearAlgebraML;
type Indices=array of integer;Vectors=array of Vector;IndexSequence=sequence of integer;
begin
 var m:=new Matrix(2,3);m[0,0]:=1;m[0,1]:=2;m[0,2]:=3;m[1,0]:=4;m[1,1]:=5;m[1,2]:=6;
 Writeln(m.Cols(2,0,2));Writeln(m.Cols());
 Writeln(m.Cols(Arr(1,0)));
 var rows:Indices->Matrix:=m.TakeRows;var sequenceRows:IndexSequence->Matrix:=m.TakeRows;
 var selected:=rows(Arr(1,0,1));Writeln(selected);Writeln(sequenceRows(Seq(0,1)));
 selected[0,0]:=99;m[0,0]:=88;Writeln(m,'|',selected);
 var full:=m.TakeRows(Arr(0,1));full[0,0]:=77;Writeln(m,'|',full);
 var none:=m.TakeRows(new integer[0]);Writeln(none.RowCount,'|',none.ColCount,'|',none);
 var zeroRows:=new Matrix(0,2);Writeln(zeroRows.Cols(1,0));
 var zeroCols:=new Matrix(2,0);var sliced:=zeroCols.TakeRows(Arr(1,0,1));Writeln(sliced.RowCount,'|',sliced.ColCount,'|',sliced);
end.
