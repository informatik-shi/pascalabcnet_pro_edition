type TFloat=real;TFloat32=single;
Holder=class
 public
  value:real:=System.Double.NaN;
  singleValue:single:=TFloat32.NegativeInfinity;
  maximum:real:=TFloat.MaxValue;
  minimum:single:=single.MinValue;
  epsilon:real:=System.Double.Epsilon;
  flag:boolean:=TFloat.NaN<=0.0;
end;
begin
 var instance:=new Holder;
 Writeln(real.IsNaN(instance.value),'|',single.IsNegativeInfinity(instance.singleValue),'|',instance.flag,'|',instance.value<=0.0);
 Writeln(instance.value.GetType.Name,'|',instance.singleValue.GetType.Name);
 Writeln(instance.maximum=real.MaxValue,'|',instance.minimum=single.MinValue,'|',instance.epsilon=real.Epsilon);
end.
