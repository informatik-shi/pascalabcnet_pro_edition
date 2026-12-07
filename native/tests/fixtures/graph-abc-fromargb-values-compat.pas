uses GraphABC;
type Paint=GraphABC.Color;PackedFactory=integer->Paint;
begin
  var packed:PackedFactory:=Color.FromArgb;
  var rgb:(integer,integer,integer)->Paint:=Paint.FromArgb;
  var argb:(integer,integer,integer,integer)->Paint:=GraphABC.Color.FromArgb;
  var alpha:(integer,Paint)->Paint:=Color.FromArgb;
  Writeln(packed(-1),'|',rgb(1,2,3),'|',argb(4,5,6,7),'|',alpha(128,clRed));
  var inferred:=Paint.FromArgb;Writeln(inferred(1));
  var boxed:object:=packed;var restored:=PackedFactory(boxed);Writeln(restored(16777215));
end.