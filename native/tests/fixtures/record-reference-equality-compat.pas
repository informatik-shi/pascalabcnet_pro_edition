uses System,System.Collections.Generic;
type Probe=class public n:integer;end;
 RefFields=record
 s:string;data:array of integer;items:List<integer>;pair:(integer,string);boxed:Object;big:BigInteger;dtype:System.Type;cls:Probe;text:System.Text.StringBuilder;hash:HashSet<integer>;sorted:SortedSet<integer>;dmap:Dictionary<integer,string>;smap:SortedDictionary<integer,string>;slist:SortedList<integer,string>;
 function Equals(other:Object):boolean;override;begin Result:=inherited Equals(other);end;
 end;
procedure Show(labelText:string;a,b:RefFields);
begin Writeln(labelText,'|',a.Equals(b),'|',Object(a).Equals(b),'|',EqualityComparer&<RefFields>.Default.Equals(a,b));end;
begin
 var a:RefFields;a.s:='same';a.data:=Arr(1,2);a.items:=new List<integer>;a.pair:=(1,'same');a.boxed:=1;a.big:=BigInteger.Parse('12345678901234567890');a.dtype:=typeof(integer);a.cls:=new Probe;a.text:=new System.Text.StringBuilder;a.hash:=new HashSet<integer>;a.sorted:=new SortedSet<integer>;a.dmap:=new Dictionary<integer,string>;a.smap:=new SortedDictionary<integer,string>;a.slist:=new SortedList<integer,string>;
 var b:=a;Show('same',a,b);
 b.s:='different';Show('string',a,b);b:=a;
 b.data:=Arr(1,2);Show('array',a,b);b:=a;
 b.items:=new List<integer>;Show('list',a,b);b:=a;
 b.pair:=(1,'same');Show('tuple',a,b);b:=a;
 b.boxed:=int64(1);Show('object',a,b);b:=a;
 b.big:=BigInteger.Parse('12345678901234567890');Show('big',a,b);b:=a;
 b.dtype:=typeof(int64);Show('type',a,b);b:=a;
 b.cls:=new Probe;Show('class',a,b);b:=a;
 b.text:=new System.Text.StringBuilder;Show('builder',a,b);b:=a;
 b.hash:=new HashSet<integer>;Show('hashset',a,b);b:=a;
 b.sorted:=new SortedSet<integer>;Show('sortedset',a,b);b:=a;
 b.dmap:=new Dictionary<integer,string>;Show('dictionary',a,b);b:=a;
 b.smap:=new SortedDictionary<integer,string>;Show('sorted-dictionary',a,b);b:=a;
 b.slist:=new SortedList<integer,string>;Show('sorted-list',a,b);b:=a;
 var saved:Object->boolean:=a.Equals;a.s:='changed';Writeln('saved|',saved(b));
end.