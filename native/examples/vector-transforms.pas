uses LinearAlgebraML;
begin
  var values:=new Vector(Arr(1,2,3,4));
  Writeln('Исходный вектор: ',values);
  var squares:=values.Apply(x->x*x);
  Writeln('Квадраты: ',squares);
  Writeln('Первые два: ',squares.Head(2));
  Writeln('Индексы квадратов больше 5: ',squares.Indices(x->x>5).ToArray);
end.
