uses GraphWPF;
begin
  var cases:=Arr&<string>(nil,',1,2','1,,2','bad,,2','bad,2','bad','1,bad,','1,2,bad','1,,bad','1  ,   2','1 2 3','1, 2 ,','1,2 ,  ','1,2 ,3','1, 2x','1 2x','1;2','bad,','1,bad,3','1,2'+#0,'1'+#0+',2','1'+#160+'2','1'+#8203+'2');
  for var i:=0 to cases.Length-1 do
  begin
    try var p:=Vector.Parse(cases[i]);Writeln(i,'|ok|',p.X,'|',p.Y);
    except on e:Exception do Writeln(i,'|',e.GetType.Name);end;
  end;
  Window.Close;
end.
