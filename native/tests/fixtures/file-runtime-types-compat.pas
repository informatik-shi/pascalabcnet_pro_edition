program FileRuntimeTypes;
uses System;
type IntFile=file of integer;
begin
 var textValue:text;var textType:()->System.Type:=textValue.GetType;Writeln(textType()=typeof(text));
 var typedValue:IntFile;var typedType:()->System.Type:=typedValue.GetType;Writeln(typedType()=typeof(IntFile));
end.
