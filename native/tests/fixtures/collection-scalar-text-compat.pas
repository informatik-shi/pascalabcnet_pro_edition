program CollectionScalarText;
uses System,System.Numerics,Collections;
begin
 var values:=new Collections.Stack<real>;values.Push(1e16);values.Push(1/3);values.Push(1.2345678901234567);values.Push(-0.0);Writeln('stack|',values.ToString);
 var data:=new DynArray<real>;data.Add(1e16);data.Add(1/3);data.Add(1.2345678901234567);data.Add(-0.0);Writeln('data|',data.ToString);
 var queue:=new Collections.Queue<real>;queue.Enqueue(1e16);queue.Enqueue(1/3);Writeln('queue|',queue.ToString);
 var numbers:=new SimpleSet<BigInteger>;numbers.Add(BigInteger.Parse('123456789012345678901234567890'));Writeln('big|',numbers.ToString);
end.
