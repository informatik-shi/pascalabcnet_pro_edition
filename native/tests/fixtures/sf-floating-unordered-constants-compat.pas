const n=real.NaN;a=n<=0.0;b=n>=0.0;c=0.0<=n;d=0.0>=n;
e=n<n;f=n>n;g=n<=n;h=n>=n;
sn=single.NaN;sz=single(0);sa=sn<=sz;sb=sn>=sz;sc=sz<=sn;sd=sz>=sn;
type Holder=class public flag:boolean:=real.NaN<=0.0;end;
function DefaultFlag(value:boolean:=real.NaN<=0.0):boolean:=value;
begin
 Writeln(DefaultFlag());var instance:=new Holder;Writeln(instance.flag);
 Writeln(a,'|',b,'|',c,'|',d,'|',e,'|',f,'|',g,'|',h);
 Writeln(sa,'|',sb,'|',sc,'|',sd);
 Writeln(real.NaN<=0.0,'|',real.NaN>=0.0,'|',0.0<=real.NaN,'|',0.0>=real.NaN);
 var x:single:=single.NaN;var zero:single:=0;
 Writeln(x<zero,'|',x>zero,'|',x<=zero,'|',x>=zero,'|',x=zero,'|',x<>zero);
 Writeln(zero<x,'|',zero>x,'|',zero<=x,'|',zero>=x);
end.
