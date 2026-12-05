uses MLUtilsABC;
begin
  Randomize(1234);var first:=Random();var supplied:boolean;
  Randomize(1234);ResolveRandomSeed(7,supplied);Writeln(Random()=first,'|',supplied);
  Randomize(1234);ResolveRandomSeed(-1,supplied);Writeln(Random()=first,'|',supplied);
end.
