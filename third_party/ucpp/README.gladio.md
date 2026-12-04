ucpp library sources from https://github.com/lpsantil/ucpp
Revision: 3e62f13c6e786d2c8eff38fbfd1da4c2ffac4a53
License: BSD-style, see LICENSE and source headers. The notice is also retained
in the resulting shared library by license.c. No separately loaded library.

Local changes:
- config.h disables mmap and requests raw pragma tokens.
- cpp.c rejects active #include directives; GLSL application includes must
  already be expanded, and shader text cannot access filesystem paths.
- macro.c emits the GLSL numeric source-string index (0) for __FILE__ rather
  than a C filename. The wrapper continues dropping #line as the existing
  translation frontend did.
- license.c retains the upstream binary notice.

The library is built without STAND_ALONE. The wrapper initializes the immutable
lexer tables once and serializes/reset all global mutable preprocessing state
for each input. Input and output are memory buffers. Host ASan/UBSan checks cover
macro lifetime and concurrent calls.
