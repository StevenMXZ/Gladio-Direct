#include "shader_preprocess.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void *run(void *arg) {
  int n = (int)(long)arg;
  char src[512], expected[64];
  snprintf(expected, sizeof(expected), "int value = %d;", n);
  for (unsigned i = 0; i < 12; i++) {
    snprintf(src, sizeof(src),
             "#version 330\n#define VALUE %d\n#if VALUE == %d\nint value = "
             "VALUE;\n#else\n#error leaked macro state\n#endif\n",
             n, n);
    char *result = gd_shader_preprocess(src, "GL_ARB_sample_shading");
    assert(result && strstr(result, expected));
    free(result);
  }
  return NULL;
}
int main(void) {
  const char *src =
      "#version 330\n"
      "#ifdef __STDC__\n#error leaked C macro\n#endif\n"
      "#define CAT_(a,b) a ## b\n#define CAT(a,b) CAT_(a,b)\n"
      "#define DECL(name,slot) uniform sampler2D name;\n"
      "#define LEVEL 3\n#if UNDEFINED || LEVEL != 3\n#error bad "
      "expression\n#endif\n"
      "#if defined(GL_core_profile) && "
      "!defined(GL_compatibility_profile)\nDECL(CAT(tex,ture),21);\n#endif\n"
      "#if 0\n#extension GL_invalid : require\n#endif\n"
      "#ifdef GL_ARB_sample_shading\n#extension GL_ARB_sample_shading : "
      "require\n#endif\n"
      "#define STATE 1\nint file = __FILE__;\nint line = __LINE__;\n";
  char *text = gd_shader_preprocess(src, "GL_ARB_sample_shading");
  assert(text);
  assert(strstr(text, "#version 330") &&
         strstr(text, "uniform sampler2D texture;"));
  assert(!strstr(text, ";;") && !strstr(text, "GL_invalid") &&
         strstr(text, "#extension GL_ARB_sample_shading : require"));
  unsigned line = 1;
  for (const char *at = src; at < strstr(src, "int line ="); at++)
    line += *at == '\n';
  char lineText[64];
  snprintf(lineText, sizeof(lineText), "int line = %u;", line);
  assert(strstr(text, "int file = 0;") && strstr(text, lineText));
  free(text);
  text = gd_shader_preprocess(
      "#version 300 es\n#if STATE || !defined(GL_ES)\n#error state "
      "leaked\n#endif\nvoid main(){}\n",
      NULL);
  assert(text);
  free(text);
  assert(
      !gd_shader_preprocess("#version 330\n#error intentional error\n", NULL));
  assert(!gd_shader_preprocess("#version 330\n#include \"not-a-real-file\"\n",
                               NULL));
  assert(!gd_shader_preprocess("#version 330\n#if 1\nint x;\n", NULL));
  pthread_t threads[4];
  for (long i = 0; i < 4; i++)
    assert(!pthread_create(&threads[i], NULL, run, (void *)i));
  for (unsigned i = 0; i < 4; i++)
    assert(!pthread_join(threads[i], NULL));
  return 0;
}
