uses MetricsABC;
begin
 var n:=65537;var y:=new integer[n];var p:=new integer[n];
 y[n-1]:=1;p[n-2]:=1;
 var value:=Metrics.AdjustedRandIndex(y,p);Writeln(value.ToString('G17'));
 n:=46342;y:=new integer[n];p:=new integer[n];for var i:=0 to n-1 do p[i]:=i mod 2;
 value:=Metrics.AdjustedRandIndex(y,p);Writeln(value.ToString('G17'),'|',(1.0/value).ToString('G17'));
end.
