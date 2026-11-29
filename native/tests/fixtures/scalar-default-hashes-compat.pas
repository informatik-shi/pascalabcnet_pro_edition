program ScalarDefaultHashes;
uses System,System.Collections.Generic;
begin
  Writeln('bool|',EqualityComparer&<boolean>.Default.GetHashCode(false),'|',EqualityComparer&<boolean>.Default.GetHashCode(true));
  Writeln('char|',EqualityComparer&<char>.Default.GetHashCode('A'),'|',EqualityComparer&<char>.Default.GetHashCode(#65535));
  Writeln('byte|',EqualityComparer&<byte>.Default.GetHashCode(1),'|',EqualityComparer&<byte>.Default.GetHashCode(255));
  Writeln('sbyte|',EqualityComparer&<shortint>.Default.GetHashCode(1),'|',EqualityComparer&<shortint>.Default.GetHashCode(-1),'|',EqualityComparer&<shortint>.Default.GetHashCode(-128));
  Writeln('int16|',EqualityComparer&<smallint>.Default.GetHashCode(1),'|',EqualityComparer&<smallint>.Default.GetHashCode(-1),'|',EqualityComparer&<smallint>.Default.GetHashCode(-32768));
  Writeln('uint16|',EqualityComparer&<word>.Default.GetHashCode(1),'|',EqualityComparer&<word>.Default.GetHashCode(65535));
  Writeln('int32|',EqualityComparer&<integer>.Default.GetHashCode(1),'|',EqualityComparer&<integer>.Default.GetHashCode(-2147483648));
  Writeln('uint32|',EqualityComparer&<longword>.Default.GetHashCode(1),'|',EqualityComparer&<longword>.Default.GetHashCode(4294967295));
  Writeln('int64|',EqualityComparer&<int64>.Default.GetHashCode(1),'|',EqualityComparer&<int64>.Default.GetHashCode(4294967296),'|',EqualityComparer&<int64>.Default.GetHashCode(-1));
  Writeln('uint64|',EqualityComparer&<uint64>.Default.GetHashCode(1),'|',EqualityComparer&<uint64>.Default.GetHashCode(4294967296),'|',EqualityComparer&<uint64>.Default.GetHashCode(18446744073709551615));
  Writeln('single|',EqualityComparer&<single>.Default.GetHashCode(1.5),'|',EqualityComparer&<single>.Default.GetHashCode(0.0),'|',EqualityComparer&<single>.Default.GetHashCode(-0.0),'|',EqualityComparer&<single>.Default.GetHashCode(Single.Parse('NaN')));
  Writeln('double|',EqualityComparer&<real>.Default.GetHashCode(1.5),'|',EqualityComparer&<real>.Default.GetHashCode(0.0),'|',EqualityComparer&<real>.Default.GetHashCode(-0.0),'|',EqualityComparer&<real>.Default.GetHashCode(StrToReal('NaN')));
end.
