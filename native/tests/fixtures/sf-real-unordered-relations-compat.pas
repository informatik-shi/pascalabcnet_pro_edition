function Compare(value:real):boolean:=value<=0.0;
begin
 var x:=real.NaN;var zero:=0.0;
 Writeln(x<zero,'|',x>zero,'|',x<=zero,'|',x>=zero,'|',x=zero,'|',x<>zero);
 Writeln(zero<x,'|',zero>x,'|',zero<=x,'|',zero>=x);
 Writeln(Compare(x));
end.
