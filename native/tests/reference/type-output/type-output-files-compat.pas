uses GraphWPF;
type Reals=List<real>;
begin
  var f:TextFile;Assign(f,'type-output.txt');Rewrite(f);
  Writeln(f,typeof(integer),'|',typeof(Point));
  Println(f,typeof(boolean),typeof(string));
  Write(f,typeof(Reals));Close(f);
  foreach var line in ReadAllLines('type-output.txt') do Writeln(line);
  DeleteFile('type-output.txt');
Window.Close;
end.
