uses SF;
procedure __InitModule__;begin Write('U');end;
procedure __FinalizeModule__;begin Write('V');end;
begin
  Write('start|');__InitModule__;SF.__InitModule__;__FinalizeModule__;SF.__FinalizeModule__;Writeln('|end');
end.
