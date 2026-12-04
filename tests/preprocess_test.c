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
  const char *continued =
      "#version 330\n#define CSEL(x) \\\n((x) + \\\n2)\n#if CSEL(1) != "
      "3\n#error bad continuation\n#endif\nint continuation=CSEL(3);\n";
  const char *cases[] = {src, continued};
  for (unsigned c = 0; c < 2; c++) {
    const char *original = cases[c];
    char *baseline = gd_shader_preprocess(original, "GL_ARB_sample_shading");
    assert(baseline);
    for (unsigned crlf = 0; crlf < 2; crlf++) {
      char *windows = malloc(strlen(original) * 2 + 1);
      assert(windows);
      size_t out = 0;
      for (const char *at = original; *at; at++) {
        if (*at == '\n') {
          windows[out++] = '\r';
          if (crlf)
            windows[out++] = '\n';
        } else
          windows[out++] = *at;
      }
      windows[out] = 0;
      text = gd_shader_preprocess(windows, "GL_ARB_sample_shading");
      assert(text && !strcmp(text, baseline));
      free(text);
      free(windows);
    }
    free(baseline);
  }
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
  /* Shared desktop/D3D shader metadata must not leave a global argument
   * tuple before a GLSL declaration. Keep the real shader interface. */
  text = gd_shader_preprocess(
      "#version 330\r\n"
      "#if GL_core_profile\r\n"
      "#define DESCRIPTORS_SRV_RANGE\r\n"
      "#define DESCRIPTORS_UAV_RANGE  \r\n"
      "#define DESCRIPTORS_CBV_RANGE\r\n"
      "#define PUSH_CBV_DESCRIPTOR\r\n"
      "#define PUSH_SRV_DESCRIPTOR\r\n"
      "#define PUSH_UAV_DESCRIPTOR\r\n"
      "#else\r\n"
      "#define DESCRIPTORS_SRV_RANGE(type, baseRegister, numDescriptors) type\r\n"
      "#endif\r\n"
      "DESCRIPTORS_SRV_RANGE(TEX2D, 16, 2) out vec2 vTexCoord;\r\n"
      "DESCRIPTORS_UAV_RANGE(TEX2D, 0, 1)\r\n"
      "DESCRIPTORS_CBV_RANGE(3, 2)\r\n"
      "PUSH_CBV_DESCRIPTOR(3)\r\n"
      "PUSH_SRV_DESCRIPTOR(4)\r\n"
      "PUSH_UAV_DESCRIPTOR(5)\r\n"
      "void main(){vTexCoord=vec2(0.5);}\r\n",
      NULL);
  assert(text && strstr(text, "out vec2 vTexCoord;"));
  assert(!strstr(text, "TEX2D") && !strstr(text, "(3, 2)") &&
         !strstr(text, "(3)") && !strstr(text, "(4)") &&
         !strstr(text, "(5)"));
  free(text);
  text = gd_shader_preprocess(
      "#version 330\n"
      "#define DESCRIPTORS_SRV_RANGE(a,b,c) c\n"
      "#define PUSH_CBV_DESCRIPTOR 7\n"
      "#define DESCRIPTORS_SRV_RANGE_OTHER 9\n"
      "int a = DESCRIPTORS_SRV_RANGE(1,2,3);\n"
      "int b = PUSH_CBV_DESCRIPTOR;\n"
      "int c = DESCRIPTORS_SRV_RANGE_OTHER;\n",
      NULL);
  assert(text && strstr(text, "int a = 3;") &&
         strstr(text, "int b = 7;") && strstr(text, "int c = 9;"));
  free(text);
  pthread_t threads[4];
  for (long i = 0; i < 4; i++)
    assert(!pthread_create(&threads[i], NULL, run, (void *)i));
  for (unsigned i = 0; i < 4; i++)
    assert(!pthread_join(threads[i], NULL));
  return 0;
}
