program ExtensionMessagesCompatibility;
uses PABCExtensions;
begin
  foreach var locale in Arr('ru','en') do begin
    __CONFIG__['locale']:=locale;
    foreach var message in Arr(
      BAD_TYPE_IN_TYPED_FILE,PARAMETER_STEP_MUST_BE_NOT_EQUAL_0,
      PARAMETER_FROM_OUT_OF_RANGE,PARAMETER_TO_OUT_OF_RANGE,
      SLICE_SIZE_AND_RIGHT_VALUE_SIZE_MUST_BE_EQUAL,
      OUT_OF_TYPE_RANGE_IN_SET_ASSIGNMENT,OUT_OF_TYPE_RANGE_IN_SET_OPERATION,
      PABCExtensions.OUT_OF_TYPE_RANGE_IN_ARR_OPERATION) do Writeln(GetTranslation(message));
  end;
end.
