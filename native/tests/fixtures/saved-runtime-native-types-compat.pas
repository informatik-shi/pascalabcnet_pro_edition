program SavedRuntimeNativeTypes;
uses System,System.Numerics,System.Text,System.Collections.Generic,Collections,IniFile;
type IntSet=set of integer;
begin
 var complexValue:=new Complex(1,2);var complexType:()->System.Type:=complexValue.GetType;Writeln(complexType()=typeof(Complex));
 var timeValue:=new DateTime(2020,1,2);var timeType:()->System.Type:=timeValue.GetType;Writeln(timeType()=typeof(DateTime));
 var spanValue:=TimeSpan.FromSeconds(2);var spanType:()->System.Type:=spanValue.GetType;Writeln(spanType()=typeof(TimeSpan));
 var listValue:=new List<integer>;var listType:()->System.Type:=listValue.GetType;Writeln(listType()=typeof(List<integer>));
 var builderValue:=new StringBuilder;var builderType:()->System.Type:=builderValue.GetType;Writeln(builderType()=typeof(StringBuilder));
 var stackValue:=new Stack<integer>;var stackType:()->System.Type:=stackValue.GetType;Writeln(stackType()=typeof(Stack<integer>));
 var setValue:IntSet:=[1,2];var setType:()->System.Type:=setValue.GetType;Writeln(setType()=typeof(IntSet));
end.
