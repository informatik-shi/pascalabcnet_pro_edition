program SFCombinatoricsFixedReference;
uses SF;
begin
  var values:array[2..4] of integer;values[2]:=1;values[3]:=2;values[4]:=3;
  var permutations:=values.Prm(2);var combinations:=values.Cmb(2);var powers:=values.Cart(2);values[2]:=7;
  Writeln(permutations.First.JtS(''),'|',combinations.First.JtS(''),'|',powers.First.JtS(''));
end.