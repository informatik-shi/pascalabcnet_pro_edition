uses GraphWPF;
type Ints=array of integer;Reals=List<real>;
begin
  Writeln(typeof(integer),'|',typeof(real),'|',typeof(boolean));
  Writeln(typeof(char),'|',typeof(string));
  Writeln(typeof(byte),'|',typeof(int64),'|',typeof(uint64));
  Writeln(typeof(Point),'|',typeof(Vector));
  Writeln(typeof(Ints),'|',typeof(Reals));
  var t:System.Type;Writeln(t);
  t:=typeof(integer);Print(t,typeof(real));Writeln('|');
  Println(typeof(boolean),typeof(string));
  var boxed:object:=typeof(integer);Writeln(boxed);
  t:=Pnt(1,2).GetType;Writeln(t);
Window.Close;
end.
