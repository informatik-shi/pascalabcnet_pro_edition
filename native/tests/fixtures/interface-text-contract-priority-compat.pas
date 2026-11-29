program InterfaceTextContractPriority;
type TextFunction=()->string;
IText=interface function ToString:string;end;
ExplicitText=class(IText)
 public function ToString:string;override;begin Result:='object';end;
 function IText.ToString:string;begin Result:='interface';end;
end;
begin
 var owner:=new ExplicitText;var target:IText:=owner;
 Writeln(target.ToString,'|',owner.ToString);
 var saved:TextFunction:=target.ToString;Writeln(saved());
end.
