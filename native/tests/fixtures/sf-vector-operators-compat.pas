uses LinearAlgebraML;
begin
  var a:=new Vector(Arr(1,2));var b:=new Vector(Arr(3,4));
  Writeln(a+b,'|',a-b,'|',a*2,'|',2*a,'|',a/2,'|',a+2,'|',2+a);
  Writeln(a,'|',b);var alias:=a;var data:=a.Data;a+=b;Writeln(a,'|',alias,'|',data,'|',Object(a)=Object(alias));
  a-=b;a*=3;Writeln(a,'|',alias);
 
  Writeln(Arr(1,2)+b,'|',b+Arr(1.0,2.0));
end.
