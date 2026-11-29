program ObjectScalarHashes;
uses System,System.Collections.Generic;
procedure Show(labelText:string;value:Object);begin Writeln(labelText,'|',EqualityComparer&<Object>.Default.GetHashCode(value));end;
begin
  Show('int16',smallint(1));Show('sbyte',shortint(-1));Show('char','A');Show('int64',int64(2147483647)+int64(2147483647)+2);
  Show('double',1.5);Show('single',single(1.5));Show('string','hello');Show('big',BigInteger.Parse('123456789012345678901234567890'));
  Show('singleNaN',Single.Parse('NaN'));Show('doubleNaN',StrToReal('NaN'));
  Writeln('typedString|',EqualityComparer&<string>.Default.GetHashCode('hello'));
end.
