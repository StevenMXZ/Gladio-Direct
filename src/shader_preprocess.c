#include "shader_preprocess.h"
#include "../third_party/ucpp/cpp.h"
#include "../third_party/ucpp/mem.h"
#include "arrays.h"
#include <ctype.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ucpp's macro tables are global. Keep their entire lifetime inside this lock;
 * all inputs/outputs are memory buffers and no GL calls occur under the lock.
 */
static pthread_mutex_t preprocessor_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_once_t lexer_once = PTHREAD_ONCE_INIT;
static void put_text(ArrayBuffer *b, const char *text) {
  ArrayBuffer_putBytes(b, text, strlen(text));
}
static bool word(const char *p, size_t n, const char *wanted) {
  return strlen(wanted) == n && !strncmp(p, wanted, n);
}
/* Teardown's shared D3D/GL header uses empty object-like macros for
 * descriptor metadata on GL, leaving call arguments behind. Accept only
 * the known empty definitions; real replacements and function-like macros
 * must retain their original meaning. */
static const char *empty_descriptor_parameters(const char *p, const char *end) {
  while (p < end && isspace((unsigned char)*p))
    p++;
  const char *name = p;
  while (p < end && (isalnum((unsigned char)*p) || *p == '_'))
    p++;
  size_t length = p - name;
  while (p < end && isspace((unsigned char)*p))
    p++;
  if (p != end)
    return NULL;
  if (word(name, length, "DESCRIPTORS_SRV_RANGE") ||
      word(name, length, "DESCRIPTORS_UAV_RANGE"))
    return "(type, baseRegister, numDescriptors)";
  if (word(name, length, "DESCRIPTORS_CBV_RANGE"))
    return "(baseRegister, numDescriptors)";
  if (word(name, length, "PUSH_CBV_DESCRIPTOR") ||
      word(name, length, "PUSH_SRV_DESCRIPTOR") ||
      word(name, length, "PUSH_UAV_DESCRIPTOR"))
    return "(shaderRegister)";
  return NULL;
}
static bool tight_before(int t) {
  return t == LBRK || t == RBRK || t == LPAR || t == RPAR || t == DOT ||
         t == SEMIC || t == COMMA;
}
static bool tight_after(int t) { return t == LBRK || t == LPAR || t == DOT; }
char *gd_shader_preprocess(const char *source, const char *extensions) {
  ArrayBuffer input = {0}, output = {0};
  /* ucpp's memory-input path does not perform the same newline handling as
     its file-input path. Canonicalize GLSL logical newlines before lexing. */
  char *normalized = NULL;
  if (strchr(source, '\r')) {
    normalized = malloc(strlen(source) + 1);
    if (!normalized)
      return NULL;
    size_t n = 0;
    for (const char *at = source; *at; at++) {
      if (*at == '\r') {
        normalized[n++] = '\n';
        if (at[1] == '\n')
          at++;
      } else
        normalized[n++] = *at;
    }
    normalized[n] = 0;
    source = normalized;
  }
  int version = 110;
  bool compatibility = false, es = false;
  /* GLSL-only directives pass through a pragma token so conditional
     extensions remain conditional. #line is dropped, as in the old parser. */
  for (const char *line = source; *line;) {
    const char *end = strchr(line, '\n');
    if (!end)
      end = line + strlen(line);
    const char *p = line;
    while (p < end && isspace((unsigned char)*p))
      p++;
    if (p < end && *p == '#') {
      const char *name = ++p;
      while (name < end && isspace((unsigned char)*name))
        name++;
      p = name;
      while (p < end && (isalnum((unsigned char)*p) || *p == '_'))
        p++;
      if (word(name, p - name, "version")) {
        version = atoi(p);
        compatibility =
            strstr(p, "compatibility") && strstr(p, "compatibility") < end;
        es = version == 100 || (strstr(p, " es") && strstr(p, " es") < end);
        put_text(&input, "#pragma GD_SHADER_VERSION");
        ArrayBuffer_putBytes(&input, p, end - p);
      } else if (word(name, p - name, "extension")) {
        put_text(&input, "#pragma GD_SHADER_EXTENSION");
        ArrayBuffer_putBytes(&input, p, end - p);
      } else if (word(name, p - name, "define")) {
        const char *args = empty_descriptor_parameters(p, end);
        if (args) {
          const char *tail = end;
          while (tail > p && isspace((unsigned char)tail[-1]))
            tail--;
          ArrayBuffer_putBytes(&input, line, tail - line);
          put_text(&input, args);
        } else
          ArrayBuffer_putBytes(&input, line, end - line);
      } else if (!word(name, p - name, "line"))
        ArrayBuffer_putBytes(&input, line, end - line);
    } else
      ArrayBuffer_putBytes(&input, line, end - line);
    ArrayBuffer_put(&input, '\n');
    line = *end ? end + 1 : end;
  }
  free(normalized);
  ArrayBuffer_put(&input, 0);
  pthread_mutex_lock(&preprocessor_mutex);
  pthread_once(&lexer_once, init_cpp);
  no_special_macros = 1;
  c99_compliant = 0;
  c99_hosted = -1;
  emit_defines = emit_assertions = emit_dependencies = 0;
  init_tables(0);
  init_include_path(NULL);
  set_init_filename("[GLSL]", 0);
  struct lexer_state ls;
  init_lexer_state(&ls);
  init_lexer_mode(&ls);
  ls.flags = LEXER | DISCARD_COMMENTS | CPLUSPLUS_COMMENTS | HANDLE_PRAGMA;
  ls.input = NULL;
  ls.input_string = (unsigned char *)input.buffer;
  ls.pbuf = 0;
  ls.ebuf = strlen(input.buffer);
  define_macro(&ls, "__LINE__=0");
  define_macro(&ls, "__FILE__=0");
  char define[80];
  snprintf(define, sizeof(define), "__VERSION__=%d", version);
  define_macro(&ls, define);
  if (es)
    define_macro(&ls, "GL_ES=1");
  else if (version >= 150)
    define_macro(&ls, compatibility ? "GL_compatibility_profile=1"
                                    : "GL_core_profile=1");
  for (const char *at = extensions ? extensions : ""; *at;) {
    while (*at == ' ')
      at++;
    const char *end = at;
    while (*end && *end != ' ')
      end++;
    if (end > at && (size_t)(end - at) < sizeof(define) - 3) {
      snprintf(define, sizeof(define), "%.*s=1", (int)(end - at), at);
      define_macro(&ls, define);
    }
    at = end;
  }
  /* Compiler-supported desktop language extension, independent of the
     older API extension spelling used for texture LOD entry points. */
  define_macro(&ls, "GL_ARB_shader_texture_lod=1");
  no_special_macros =
      0; /* Only GLSL builtins above receive special expansion. */
  enter_file(&ls, ls.flags);
  int status, previous = NONE, depth = 0, parens = 0;
  bool failed = false;
  while ((status = lex(&ls)) < CPPERR_EOF) {
    if (status) {
      failed = true;
      continue;
    }
    struct token *t = ls.ctok;
    if (t->type == NEWLINE || t->type == CONTEXT || t->type == COMMENT)
      continue;
    if (t->type == PRAGMA) {
      if (output.size && output.buffer[output.size - 1] != '\n')
        ArrayBuffer_put(&output, '\n');
      const char *p = t->name;
      while (isspace((unsigned char)*p))
        p++;
      if (!strncmp(p, "GD_SHADER_VERSION", 17)) {
        put_text(&output, "#version");
        put_text(&output, p + 17);
        ArrayBuffer_put(&output, '\n');
      } else if (!strncmp(p, "GD_SHADER_EXTENSION", 19)) {
        put_text(&output, "#extension");
        put_text(&output, p + 19);
        ArrayBuffer_put(&output, '\n');
      }
      previous = NONE;
      continue;
    }
    /* Desktop permits empty global declarations; ES drivers may reject
       the extra ';' after a macro which already emits a declaration. */
    if (!depth && t->type == SEMIC && (previous == SEMIC || previous == NONE))
      continue;
    if (output.size && output.buffer[output.size - 1] != '\n' &&
        !tight_before(t->type) && !tight_after(previous))
      ArrayBuffer_put(&output, ' ');
    put_text(&output,
             STRING_TOKEN(t->type) ? t->name : operators_name[t->type]);
    if (t->type == LBRA)
      depth++;
    else if (t->type == RBRA && depth)
      depth--;
    if (t->type == LPAR)
      parens++;
    else if (t->type == RPAR && parens)
      parens--;
    if (t->type == LBRA || t->type == RBRA || (t->type == SEMIC && !parens))
      ArrayBuffer_put(&output, '\n');
    previous = t->type;
    if (output.size > 16 * 1024 * 1024) {
      failed = true;
      break;
    }
  }
  if (status != CPPERR_EOF || ls.ifnest || check_cpp_errors(&ls))
    failed = true;
  wipeout();
  free_lexer_state(&ls);
  pthread_mutex_unlock(&preprocessor_mutex);
  ArrayBuffer_free(&input);
  ArrayBuffer_put(&output, 0);
  if (failed) {
    ArrayBuffer_free(&output);
    return NULL;
  }
  return output.buffer;
}
