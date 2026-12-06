uses LinearAlgebraML;
begin
 var a:Matrix:=Arr(Arr(1.0,2.0),Arr(3.0,4.0));var b:Matrix:=Arr(Arr(5.0,6.0),Arr(7.0,8.0));var x:=new Vector(Arr(2,3));
 Writeln(a+b,'|',a-b,'|',a*b,'|',a*x);
 Writeln(a*2,'|',2*a,'|',a*2.0,'|',2.0*a);
 var aliasValue:=a;a+=b;Writeln(a,'|',aliasValue,'|',Object(a)=Object(aliasValue));a-=b;a*=2;Writeln(a,'|',aliasValue);
end.
