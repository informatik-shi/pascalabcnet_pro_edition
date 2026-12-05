program SFJoinAliasesReference;
uses SF;
begin
  var values:=Arr(1,2,3);Writeln(values.JtS,'|',values.JtS(','),'|',values.ToS('/'),'|',values.Str);
  var words:=Arr('one','two');Writeln(words.Concat,'|',words.JtS,'|',words.Str);
  var chars:=Arr('a','b');Writeln(chars.JtS,'|',chars.JtS('-'),'|',chars.Str);
  var text:='abc';Writeln(text.JtS('/'),'|',text.Str);
  var lazy:=Range(1,4).Where(x->x mod 2=0);Writeln(lazy.JtS,'|',lazy.ToS(':'));
  var empty:=new integer[0];Writeln('<',empty.JtS,'>|<',empty.Str,'>');
end.