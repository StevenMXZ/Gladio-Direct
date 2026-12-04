#ifndef GD_SHADER_PREPROCESS_H
#define GD_SHADER_PREPROCESS_H
/* Owned in-memory source. NULL indicates a preprocessing error. */
char* gd_shader_preprocess(const char* source, const char* extensions);
#endif
