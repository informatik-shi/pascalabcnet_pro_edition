# ParameterAttributes reference

Reference outputs were produced by the repository's original
`bin/pabcnetcclear.exe` on Windows. The original compiler and .NET runtime
are development-only tools and are absent from the native portable package.

`parameter-flags-compat.pas` verifies all 11 enum values, decimal/hexadecimal
and flags formatting, parameter metadata for ordinary, constant-default and
nonconstant-default accessors, bit operations, `HasFlag`, `IsRetval` and boxing.
`parameter-flags-qualified-compat.pas` uses fully qualified names without
importing `System.Reflection`, a type alias, integer and enum payloads in
`Object`, signed unnamed values, `Ord`, `Succ` and `Pred`.

The original compilation matrix uses this recipe, replacing INPUT:

```pascal
uses System.Reflection;
type Other=(One=1,Many=4112);
begin
  var inputValue:=INPUT;
  Writeln(ParameterAttributes(inputValue));
end.
```

| INPUT | Original compilation |
| --- | --- |
| `integer(16)` | accepted |
| `byte(16)`, `shortint(16)`, `smallint(16)`, `word(16)` | rejected |
| `longword(16)`, `int64(16)`, `uint64(16)` | rejected |
| `single(16)`, `real(16)`, `char(16)`, `true`, `Other.Many` | rejected |

This differs from extraction through `Object`: boxed `Int32` and another
`Int32`-backed enum are accepted, while boxed `Int64` and `String` produce
`InvalidCastException`. The native diagnostics tests exercise the rejected
direct conversions and incompatible boxed payloads, preserving EN/RU messages.
The source also rejects `Low`/`High` for this system enum; these are rejected
during native compilation and bytecode verification. Remaining general
`System.Enum` APIs and `Enum.BaseType` are outside this completed stage.

`property-flags-compat.pas` adds all 9 `MemberTypes` values and all 8
`PropertyAttributes` values. Its reference covers `MemberInfo.MemberType`,
`PropertyInfo.MemberType`, `Attributes`, `IsSpecialName`, a default indexer,
a static property and a `Countries` property with a custom attribute.
`property-flags-qualified-compat.pas` checks flag combinations and Object
extraction without importing `System.Reflection`. Additional original
compilations accept `integer(16)` and reject `byte(16)` and `Other.Many`
for direct conversions to either enum, using the recipe above.

`reflection-enum-properties-compat.pas` checks these enums as reflected
property results and index parameter types. A default `ParameterAttributes`
constant remains an enum in `DefaultValue` and `Int32` in `RawDefaultValue`;
type filters and invocation preserve the same closed type universe.
