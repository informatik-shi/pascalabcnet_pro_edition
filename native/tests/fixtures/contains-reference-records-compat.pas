program ContainsReferenceNativeRecords;
{ Original reference compiler loads System.Data.dll; native SQL types are built in. }
uses PABCExtensions;
procedure Check(t:System.Type);begin Writeln(t.Name,'|',ContainsReferenceTypes(t));end;
begin
  Check(typeof(System.Data.SqlTypes.SqlBoolean));Check(typeof(System.Data.SqlTypes.SqlByte));
  Check(typeof(System.Data.SqlTypes.SqlInt16));Check(typeof(System.Data.SqlTypes.SqlInt32));Check(typeof(System.Data.SqlTypes.SqlInt64));
  Check(typeof(System.Data.SqlTypes.SqlSingle));Check(typeof(System.Data.SqlTypes.SqlDouble));Check(typeof(System.Data.SqlTypes.SqlString));
  Check(typeof(System.Data.SqlTypes.SqlDecimal));Check(typeof(System.Data.SqlTypes.SqlMoney));Check(typeof(System.Data.SqlTypes.SqlDateTime));
  Check(typeof(System.Data.SqlTypes.SqlGuid));Check(typeof(System.Data.SqlTypes.SqlBinary));
  Check(typeof(System.DateTimeOffset));Check(typeof(IntRange));Check(typeof(RealRange));
  Check(typeof(System.Collections.Generic.KeyValuePair<integer,integer>));
  Check(typeof(System.Collections.Generic.KeyValuePair<integer,string>));
end.