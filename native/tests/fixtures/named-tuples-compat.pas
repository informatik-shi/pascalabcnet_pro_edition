uses System,System.Collections.Generic;
type T1=Tuple<integer>;
T2=System.Tuple<integer,string>;
T3=Tuple<integer,integer,integer>;
T4=Tuple<integer,integer,integer,integer>;
T5=Tuple<integer,integer,integer,integer,integer>;
T6=Tuple<integer,integer,integer,integer,integer,integer>;
T7=Tuple<integer,integer,integer,integer,integer,integer,integer>;PairAlias=(integer,string);Nested=Tuple<T1,T2>;ValueRecord=record n:integer;end;Wrapped=Tuple<ValueRecord>;ByteTuple=Tuple<byte>;
function Echo(value:T2):T2;begin Result:=value;end;
function Next(value:integer):integer;begin Write(value);Result:=value;end;
begin
var v1:=new T1(1);Writeln('1|',v1.Item1,'|',v1.GetType.Name,'|',v1.GetHashCode=EqualityComparer&<T1>.Default.GetHashCode(v1),'|',v1.Equals(new T1(1)));
var v2:=new T2(1,'text');Writeln('2|',v2.Item1,'|',v2.GetType.Name,'|',v2.GetHashCode=EqualityComparer&<T2>.Default.GetHashCode(v2),'|',v2.Equals(new T2(1,'text')));
var v3:=new T3(1,2,3);Writeln('3|',v3.Item1,'|',v3.GetType.Name,'|',v3.GetHashCode=EqualityComparer&<T3>.Default.GetHashCode(v3),'|',v3.Equals(new T3(1,2,3)));
var v4:=new T4(1,2,3,4);Writeln('4|',v4.Item1,'|',v4.GetType.Name,'|',v4.GetHashCode=EqualityComparer&<T4>.Default.GetHashCode(v4),'|',v4.Equals(new T4(1,2,3,4)));
var v5:=new T5(1,2,3,4,5);Writeln('5|',v5.Item1,'|',v5.GetType.Name,'|',v5.GetHashCode=EqualityComparer&<T5>.Default.GetHashCode(v5),'|',v5.Equals(new T5(1,2,3,4,5)));
var v6:=new T6(1,2,3,4,5,6);Writeln('6|',v6.Item1,'|',v6.GetType.Name,'|',v6.GetHashCode=EqualityComparer&<T6>.Default.GetHashCode(v6),'|',v6.Equals(new T6(1,2,3,4,5,6)));
var v7:=new T7(1,2,3,4,5,6,7);Writeln('7|',v7.Item1,'|',v7.GetType.Name,'|',v7.GetHashCode=EqualityComparer&<T7>.Default.GetHashCode(v7),'|',v7.Equals(new T7(1,2,3,4,5,6,7)));Writeln('alias|',typeof(T2)=typeof(PairAlias),'|',Echo((1,'text')).Item2);
var nestedValue:=new Nested(v1,v2);Writeln('nested|',nestedValue.Item1.Item1,'|',nestedValue.Item2.Item2);
var original:ValueRecord;original.n:=7;var wrappedValue:=new Wrapped(original);original.n:=9;Writeln('record|',wrappedValue.Item1.n);
var negative:integer:=-1;var byteValue:=new ByteTuple(negative);Writeln('byte|',byteValue.Item1);
var equalsValue:Object->boolean:=v1.Equals;var hashValue:()->integer:=v1.GetHashCode;v1:=new T1(9);Writeln('saved|',equalsValue(new T1(1)),'|',hashValue());
var ordered:=new T2(Next(1),Next(2).ToString);Writeln('|',ordered.Item1,'|',ordered.Item2);
Writeln('single|',(new T1(7)).ToString,'|',Comparer&<T1>.Default.Compare(new T1(1),new T1(2)));
Writeln('null-string|',(new Tuple<string>(nil)).ToString,'|',(new Tuple<string>(nil)).Equals(new Tuple<string>(nil)),'|',(new Tuple<string>(nil)).GetHashCode);
Writeln('null-object|',(new Tuple<Object>(nil)).ToString,'|',(new Tuple<Object>(nil)).Equals(new Tuple<Object>(nil)),'|',(new Tuple<Object>(nil)).GetHashCode);
Writeln('pair-text|',v2.ToString);
var textValue:()->string:=v1.ToString;v1:=new T1(17);Writeln('saved-text|',textValue());
end.