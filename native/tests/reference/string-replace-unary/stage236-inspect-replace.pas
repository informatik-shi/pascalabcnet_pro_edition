uses System.Reflection;
begin
  var a:=Assembly.LoadFrom('native/build/stage236-replace-one.exe');
  foreach var t in a.GetTypes do
    foreach var m in t.GetMethods(BindingFlags.Public or BindingFlags.NonPublic or BindingFlags.Static) do
      if m.Name='$Main' then
      begin
        var il:=m.GetMethodBody.GetILAsByteArray;
        for var i:=0 to il.Length-5 do
          if (il[i]=40) or (il[i]=111) or (il[i]=115) then
            try
              var called:=m.Module.ResolveMethod(System.BitConverter.ToInt32(il,i+1));
              Writeln(i,'|',called.DeclaringType.FullName,'|',called.IsStatic,'|',called.ToString);
            except end;
      end;
end.
