// Слова одинаковой длины попадают в одну группу.
uses SF;

begin
  var words := Arr('Pascal', 'Qt', 'C++', 'native', 'arrays', 'VM');
  var groups := words.GrBy(textValue -> textValue.Length);

  foreach var groupItems in groups do
    Writeln('Длина ', groupItems.Key, ': ', groupItems.ToArray);
end.
