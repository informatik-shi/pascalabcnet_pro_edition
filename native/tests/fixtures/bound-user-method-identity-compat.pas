program BoundUserMethodIdentity;
uses System.Collections.Generic;
type Getter=()->integer;
IValue=interface
 function GetValue:integer;
end;
BaseValue=class(IValue)
 public n:integer;
 function GetValue:integer;virtual;begin Result:=n;end;
end;
DerivedValue=class(BaseValue)
 public function GetValue:integer;override;begin Result:=n+1;end;
end;
RecordValue=record(IValue)
 public n:integer;
 function GetValue:integer;begin n+=1;Result:=n;end;
end;
begin
 var eq:=EqualityComparer&<Getter>.Default;
 var owner:=new BaseValue;owner.n:=3;
 var a:Getter:=owner.GetValue;var b:Getter:=owner.GetValue;
 var iface:IValue:=owner;var c:Getter:=iface.GetValue;
 Writeln(a=b,'|',eq.Equals(a,b),'|',eq.Equals(a,c),'|',eq.GetHashCode(a)=eq.GetHashCode(c));
 var baseView:BaseValue:=new DerivedValue;baseView.n:=7;
 var derivedView:=DerivedValue(baseView);var view:IValue:=baseView;
 var d:Getter:=baseView.GetValue;var e:Getter:=derivedView.GetValue;var f:Getter:=view.GetValue;
 Writeln(d(),'|',e(),'|',f(),'|',eq.Equals(d,e),'|',eq.Equals(d,f));
 var r:RecordValue;r.n:=10;var g:Getter:=r.GetValue;var h:Getter:=r.GetValue;
 var boxed:IValue:=r;var aliasBox:=boxed;var i:Getter:=boxed.GetValue;var j:Getter:=aliasBox.GetValue;
 Writeln(eq.Equals(g,h),'|',eq.Equals(i,j),'|',eq.GetHashCode(i)=eq.GetHashCode(j));
 Writeln(g(),'|',h(),'|',i(),'|',j(),'|',r.n);
 var values:=new HashSet<Getter>(Arr(a,b,c,d,e,f,g,h,i,j));Writeln(values.Count);
 var other:=new BaseValue;var k:Getter:=other.GetValue;Writeln(eq.Equals(a,k));
end.
