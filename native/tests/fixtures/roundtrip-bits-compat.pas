program RoundTripBitsCompatibility;
begin
  var unsignedFile:file of uint64;Assign(unsignedFile,'.native-roundtrip-real.dat');Rewrite(unsignedFile);
  var bits:uint64:=88172645463325252;
  for var i:=1 to 8192 do begin
    bits:=bits xor (bits shl 13);bits:=bits xor (bits shr 7);bits:=bits xor (bits shl 17);
    Write(unsignedFile,bits);
  end;
  Close(unsignedFile);
  var realFile:file of real;Assign(realFile,'.native-roundtrip-real.dat');Reset(realFile);
  for var i:=1 to 8192 do begin var value:real;Read(realFile,value);Writeln(value.ToString('R'));end;
  Close(realFile);DeleteFile('.native-roundtrip-real.dat');
  var wordFile:file of longword;Assign(wordFile,'.native-roundtrip-single.dat');Rewrite(wordFile);
  var wordBits:longword:=2463534242;
  for var i:=1 to 8192 do begin
    wordBits:=wordBits xor (wordBits shl 13);wordBits:=wordBits xor (wordBits shr 17);wordBits:=wordBits xor (wordBits shl 5);
    Write(wordFile,wordBits);
  end;
  Close(wordFile);
  var singleFile:file of single;Assign(singleFile,'.native-roundtrip-single.dat');Reset(singleFile);
  for var i:=1 to 8192 do begin var value:single;Read(singleFile,value);Writeln(value.ToString('r'));end;
  Close(singleFile);DeleteFile('.native-roundtrip-single.dat');
end.
