uses GraphABC;

const accent = clCornflowerBlue;

begin
  Writeln('Named color: ', accent);
  Writeln('ARGB: ', accent.ToArgb, ', name: ', accent.Name);
  var sameChannels := ARGB(accent.A, accent.R, accent.G, accent.B);
  Writeln('Same channels: ', sameChannels);
  Writeln('Same color value: ', accent = sameChannels);
  Writeln('Default window size: ', defaultWindowWidth, ' x ', defaultWindowHeight);
end.
