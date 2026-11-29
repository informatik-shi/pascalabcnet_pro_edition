uses System,System.Collections.Generic;
type Plain=class end;
 Person=class(IComparable)
 public
 n:integer;
 constructor Create(value:integer);begin n:=value;end;
 function CompareTo(other:Object):integer;virtual;
 begin if other=nil then Result:=1 else if other.GetType=typeof(Person) then Result:=n-Person(other).n else Result:=17;end;
 end;
 Child=class(Person)
 public constructor Create(value:integer);begin inherited Create(value);end;
 function CompareTo(other:Object):integer;override;begin Result:=23;end;
 end;
 Dual=class(IComparable<Dual>,IComparable)
 public
 function CompareTo(other:Dual):integer;begin Result:=7;end;
 function CompareTo(other:Object):integer;begin Result:=9;end;
 end;
begin
 var a:=new Person(1);var b:=new Person(2);var plainValue:=new Plain;
 Writeln(Comparer&<Person>.Default.Compare(a,b),'|',Comparer&<Object>.Default.Compare(a,b));
 Writeln(Comparer&<Object>.Default.Compare(a,plainValue),'|',Comparer&<Object>.Default.Compare(plainValue,a));
 Writeln(Comparer&<Person>.Default.Compare(nil,a),'|',Comparer&<Person>.Default.Compare(a,nil),'|',Comparer&<Person>.Default.Compare(a,a));
 var target:IComparable:=a;Writeln(target.CompareTo(b),'|',target.CompareTo(nil));
 Writeln(typeof(IComparable).FullName,'|',typeof(IComparable).IsInterface,'|',target.GetType.Name);
 Writeln(Comparer&<Person>.Default.GetType.Name,'|',Comparer&<IComparable>.Default.GetType.Name);
 Writeln(Comparer&<IComparable>.Default.Compare(a,b));
 var childValue:Person:=new Child(1);Writeln(Comparer&<Person>.Default.Compare(childValue,b),'|',Comparer&<Object>.Default.Compare(childValue,b));
 var x:=new Dual;var y:=new Dual;Writeln(Comparer&<Dual>.Default.Compare(x,y),'|',Comparer&<Object>.Default.Compare(x,y),'|',Comparer&<Dual>.Default.Compare(x,x),'|',Comparer&<Object>.Default.Compare(x,x));
 var values:=new List<Person>;values.Add(b);values.Add(a);values.Sort;Writeln(values[0].n,'|',values[1].n);
end.