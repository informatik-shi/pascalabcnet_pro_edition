program ExplicitSequenceNil;
begin
  var numbers:=Arr(1,2);Writeln(Seq&<Object>(numbers).Count,'|',Seq&<Object>(numbers).First.GetType.Name);
  for var i:=0 to 3 do
    try
      case i of
        0:Writeln('int-empty|',Seq&<integer>().Count);
        1:Writeln('string|',Seq&<string>(nil).Count);
        2:begin var values:array of integer:=nil;Writeln('intarray|',Seq&<integer>(values).Count);end;
        3:begin var values:array of string:=nil;Writeln('objectarray|',Seq&<Object>(values).Count,'|',Seq&<Object>(values).First=nil);end;
      end;
    except
      on e:Exception do Writeln(i,'|',e.GetType.Name);
    end;
end.
