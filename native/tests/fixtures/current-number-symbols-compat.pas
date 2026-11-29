begin
  var current:=NumberFormatInfo.CurrentInfo;
  var invariant:=NumberFormatInfo.InvariantInfo;
  var created:=new NumberFormatInfo;
  var factory:=NumberFormat('.',',');
  Writeln(current.PositiveInfinitySymbol,'|',current.NegativeInfinitySymbol,'|',current.NaNSymbol);
  Writeln(invariant.PositiveInfinitySymbol,'|',invariant.NegativeInfinitySymbol,'|',invariant.NaNSymbol);
  Writeln(created.PositiveInfinitySymbol,'|',factory.PositiveInfinitySymbol);
  var value:=StrToReal('Infinity');
  Writeln(value.ToString('R'),'|',value.ToString('R',invariant),'|',Format('{0:R}',value));
end.
