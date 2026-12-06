function Adaptive(n:integer):integer:=Max(100,n*n*10);
begin foreach var n in Arr(0,1,3,4,100,1000,14654,14655,46340,46341,65536,integer.MaxValue) do Writeln(n,'|',Adaptive(n));end.
