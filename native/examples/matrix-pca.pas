uses LinearAlgebraML;
begin
  var data := new Matrix(3, 2);
  data[0, 0] := 1; data[0, 1] := 2;
  data[1, 0] := 3; data[1, 1] := 4;
  data[2, 0] := 5; data[2, 1] := 6;
  var result := data.PCA(1);
  Writeln('Компоненты: ', result.Item1);
  Writeln('Дисперсии: ', result.Item2);
  var gram := result.Item1.Transpose * result.Item1;
  Writeln('Ортогональность: ', Abs(gram[0, 0] - 1) < 1e-10);
end.
