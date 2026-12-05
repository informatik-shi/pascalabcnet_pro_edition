program SFReadersCompatibility;
uses SF;
begin
  var readInt:FunI:=RI;
  Writeln(readInt(),'|',SF.RI64,'|',RBI,'|',RR,'|',RC);
  Writeln(RS);
  Writeln(SF.RL,'|',RL);
  Writeln(RlnI,'|',RlnI64,'|',RlnBI,'|',RlnR,'|',RlnC,'|',RlnS);
  var saved:SF.FunR:=SF.RR;
  Writeln(saved());
end.
