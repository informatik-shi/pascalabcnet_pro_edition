uses MLUtilsABC,System.Collections.Generic;
type SeedFactory=function(seed:integer;var supplied:boolean):integer;
begin
  var supplied:=False;
  foreach var seed in Arr(0,1,MaxInt) do Writeln(ResolveRandomSeed(seed,supplied),'|',supplied);
  foreach var seed in Arr(-1,-97,(not MaxInt)) do begin var value:=MLUtilsABC.ResolveRandomSeed(seed,supplied);Writeln((value>=0) and (value<=MaxInt),'|',supplied);end;
  var first:SeedFactory:=MLUtilsABC.ResolveRandomSeed;var again:SeedFactory:=MLUtilsABC.ResolveRandomSeed;
  Writeln(first(42,supplied),'|',supplied,'|',first=again,'|',EqualityComparer&<SeedFactory>.Default.Equals(first,again));
end.
