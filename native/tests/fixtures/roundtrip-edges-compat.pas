program RoundTripEdgesCompatibility;
begin
  var data64:=new uint64[18](1,2,4503599627370495,4503599627370496,4503599627370497,
    4607182418800017408,4607182418800017407,4607182418800017409,
    4845873199050653696,4845873199050653695,4845873199050653697,
    9218868437227405311,9223372036854775808,9223372036854775809,
    9227875636482146304,18442240474082181119,9218868437227405312,9221120237041090560);
  var bits64:file of uint64;Assign(bits64,'.native-roundtrip-edges64.dat');Rewrite(bits64);
  foreach var bits in data64 do Write(bits64,bits);Close(bits64);
  var realFile:file of real;Assign(realFile,'.native-roundtrip-edges64.dat');Reset(realFile);
  foreach var bits in data64 do begin var value:real;Read(realFile,value);Writeln(value.ToString('R'));end;
  Close(realFile);DeleteFile('.native-roundtrip-edges64.dat');
  var data32:=new longword[18](1,2,8388607,8388608,8388609,1065353216,1065353215,1065353217,
    1266679808,1266679807,1266679809,2139095039,2147483648,2147483649,
    2155872256,4286578687,2139095040,2143289344);
  var bits32:file of longword;Assign(bits32,'.native-roundtrip-edges32.dat');Rewrite(bits32);
  foreach var bits in data32 do Write(bits32,bits);Close(bits32);
  var singleFile:file of single;Assign(singleFile,'.native-roundtrip-edges32.dat');Reset(singleFile);
  foreach var bits in data32 do begin var value:single;Read(singleFile,value);Writeln(value.ToString('r'));end;
  Close(singleFile);DeleteFile('.native-roundtrip-edges32.dat');
  var formatInfo:=NumberFormat('::','_');formatInfo.PositiveSign:='plus';formatInfo.NegativeSign:='minus';
  var value:real:=1.0/3;Writeln(value.ToString('R',formatInfo));value:=-1e20;Writeln(value.ToString('R',formatInfo));
end.
