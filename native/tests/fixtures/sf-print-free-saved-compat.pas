program SFPrintFreeSavedReference;
uses SF,System,System.Collections.Generic;
type ObjectAction=procedure(value:Object);StringAction=procedure(value:string);
  ObjectArray=array of Object;ArrayAction=procedure(value:ObjectArray);
begin
  var objectProc:ObjectAction:=SF.Pr;var stringProc:StringAction:=SF.Pr;var arrayProc:ArrayAction:=SF.Pr;var lineProc:ArrayAction:=SF.Prln;
  objectProc(7);stringProc('x');arrayProc(Arr(Object(1),Object(2)));lineProc(Arr(Object('end')));
  var sameObject:ObjectAction:=SF.Pr;var sameArray:ArrayAction:=SF.Pr;
  Writeln(EqualityComparer&<ObjectAction>.Default.Equals(objectProc,sameObject),'|',EqualityComparer&<ArrayAction>.Default.Equals(arrayProc,sameArray),'|',EqualityComparer&<ArrayAction>.Default.Equals(arrayProc,lineProc));
end.