program BoundInterfaceMethodIdentity;
uses System.Collections.Generic;
type Getter=()->integer;
ILeft=interface function ReadValue:integer;end;
IRight=interface function ReadValue:integer;end;
IPart=interface function ReadValue:integer;end;
OwnerValue=class(ILeft,IRight,IPart)
 public function ReadValue:integer:=1;
 function IPart.ReadValue:integer:=2;
end;
TextFunction=()->string;
IText=interface function ToString:string;end;
TextValue=class(IText)
 public function ToString:string;override;begin Result:='text';end;
end;
begin
 var owner:=new OwnerValue;var left:ILeft:=owner;var right:IRight:=owner;var part:IPart:=owner;
 var a:Getter:=owner.ReadValue;var b:Getter:=left.ReadValue;var c:Getter:=right.ReadValue;var d:Getter:=part.ReadValue;
 var eq:=EqualityComparer&<Getter>.Default;
 Writeln(eq.Equals(a,b),'|',eq.Equals(b,c),'|',eq.Equals(a,d),'|',d());
 Writeln(eq.GetHashCode(a)=eq.GetHashCode(c),'|',(new HashSet<Getter>(Arr(a,b,c,d))).Count);
 var textOwner:=new TextValue;var textView:IText:=textOwner;var boxed:Object:=textOwner;
 var one:TextFunction:=textOwner.ToString;var two:TextFunction:=textView.ToString;var three:TextFunction:=boxed.ToString;
 var textEq:=EqualityComparer&<TextFunction>.Default;
 Writeln(textEq.Equals(one,two),'|',textEq.Equals(two,three),'|',textEq.GetHashCode(one)=textEq.GetHashCode(two));
end.
