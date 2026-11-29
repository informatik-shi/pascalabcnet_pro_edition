program ComparerMethodCaptures;
uses System,System.Collections.Generic;
type Residue=class(IEqualityComparer<integer>)
  public
    modulus:integer;
    constructor(value:integer);begin modulus:=value;end;
    function Equals(first,second:integer):boolean;begin Result:=first mod modulus=second mod modulus;end;
    function GetHashCode(value:integer):integer;begin Result:=value mod modulus;end;
  end;
var original:Residue;calls:integer;
function Input:IEqualityComparer<integer>;begin Inc(calls);Result:=original;end;
begin
  original:=new Residue(10);calls:=0;
  var hash:integer->integer:=Input().GetHashCode;
  var receiver:IEqualityComparer<integer>:=original;
  var same:function(first,second:integer):boolean:=receiver.Equals;
  receiver:=new Residue(100);Writeln(hash(27),'|',receiver.GetHashCode(27),'|',same(7,17),'|',calls);
  original.modulus:=6;Writeln(hash(27),'|',same(3,9));
  var ordering:=Comparer&<integer>.Default;
  var compare:function(first,second:integer):integer:=ordering.Compare;
  Writeln(compare(1,2),'|',compare(2,1),'|',compare(2,2));
  var reversed:IComparer<integer>:=Comparer&<integer>.Create((first,second)->second-first);
  var saved:function(first,second:integer):integer:=reversed.Compare;
  reversed:=ordering;Writeln(saved(1,2),'|',reversed.Compare(1,2));
end.
