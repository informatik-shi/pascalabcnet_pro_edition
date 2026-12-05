uses SF;
begin
  var action:=SF.__InitModule__;var finish:=__FinalizeModule__;
  action;finish;Writeln(action<>finish);
end.
