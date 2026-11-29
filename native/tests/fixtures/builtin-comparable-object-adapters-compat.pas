uses System,System.Collections.Generic;
type Tone=(Low,High);
procedure Check(labelValue:string;first,second:Object);
begin var comparable:IComparable:=IComparable(first);Writeln(labelValue,'|',comparable.CompareTo(second),'|',comparable.CompareTo(nil),'|',comparable.GetType.Name,'|',Object(comparable)=first);end;
begin
 Check('integer',1,2);Check('byte',byte(0),byte(255));Check('smallint',smallint(-32768),smallint(32767));Check('word',word(0),word(65535));
 Check('int64',int64(1),int64(2));Check('uint64',uint64(1),uint64(2));Check('boolean',True,False);Check('char','a','z');Check('string','abc','abd');
 Check('single',Single.NaN,single(1));Check('real',real(1),real(2));Check('big',BigInteger(1),BigInteger(2));Check('enum',Low,High);
 Check('date',new DateTime(2020,1,1),new DateTime(2021,1,1));Check('tuple',Tuple.Create(1),Tuple.Create(2));
 var a:IComparable:=IComparable(Object(1));var b:IComparable:=IComparable(Object(2));Writeln('comparer|',Comparer&<IComparable>.Default.Compare(a,b),'|',Comparer&<IComparable>.Default.Compare(a,a),'|',Comparer&<IComparable>.Default.Compare(nil,a));
end.