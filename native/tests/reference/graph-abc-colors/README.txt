GraphABC color reference

The five graph-abc-color*.pas programs were compiled with the repository's original PascalABC.NET compiler and bin/Lib/GraphABC.pcu. They capture 531 rows through an explicit UTF-8 StreamWriter: the source WinForms platform redirects ordinary console output to its UI. The adapter only changes the output sink and appends CloseWindow after flushing the reference; it does not assert native window or IO lifecycle compatibility. The fixture programs under tests/fixtures exercise the same data expressions using native Writeln.

The 512-row matrix checks byte channels, signed ARGB and hexadecimal names. Other cases check default versus constructed state, record copies, saved functions, shared seeded Random, read-only properties, qualification and both Color import orders. Six source compiler rejections are recorded separately. Three GraphWPF rows independently cover the existing byte-ARGB color's framework text.

Palette constants, further Color APIs, GraphABC.Point, drawing and window/event/IO behavior remain pending. These references establish a partial Color data profile, not full GraphABC compatibility. See metadata.json for source/compiler/library hashes.
