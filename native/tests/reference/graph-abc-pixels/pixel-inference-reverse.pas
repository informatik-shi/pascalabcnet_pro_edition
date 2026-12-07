uses GraphWPF,GraphABC;
var writer:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage246-title-oracle\pixel-inference-reverse.out',false,new System.Text.UTF8Encoding(false));
begin
 var p:=SetPixel;foreach var parameter in p.GetType.GetMethod('Invoke').GetParameters do writer.WriteLine(parameter.ParameterType.FullName);writer.Close;GraphABC.CloseWindow;
end.