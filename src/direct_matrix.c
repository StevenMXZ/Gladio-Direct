#include "direct_api.h"
#include <limits.h>
static GLfloat *transpose_matrix(GLsizei count, unsigned columns, unsigned rows, const GLfloat *input) {
    size_t components = columns * rows;
    if ((size_t)count > SIZE_MAX / components / sizeof(GLfloat)) {
        gd_api_error(GL_OUT_OF_MEMORY);
        return NULL;
    }
    GLfloat *output = malloc((size_t)count * components * sizeof(GLfloat));
    if (!output) {
        gd_api_error(GL_OUT_OF_MEMORY);
        return NULL;
    }
    for (GLsizei m = 0; m < count; m++)
        for (unsigned c = 0; c < columns; c++)
            for (unsigned r = 0; r < rows; r++)
                output[(size_t)m * components + c * rows + r] =
                    input[(size_t)m * components + r * columns + c];
    return output;
}
API(void, glUniformMatrix2fv, (GLint location, GLsizei count, GLboolean transpose, const GLfloat *values)) {
    if (!gd_api_state_change())
        return;
    if (count < 0) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    if (!transpose || !count || location < 0) {
        glUniformMatrix2fv(location, count, GL_FALSE, values);
        return;
    }
    GLfloat *data = transpose_matrix(count, 2, 2, values);
    if (data) {
        glUniformMatrix2fv(location, count, GL_FALSE, data);
        free(data);
    }
}
API(void, glUniformMatrix3fv, (GLint location, GLsizei count, GLboolean transpose, const GLfloat *values)) {
    if (!gd_api_state_change())
        return;
    if (count < 0) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    if (!transpose || !count || location < 0) {
        glUniformMatrix3fv(location, count, GL_FALSE, values);
        return;
    }
    GLfloat *data = transpose_matrix(count, 3, 3, values);
    if (data) {
        glUniformMatrix3fv(location, count, GL_FALSE, data);
        free(data);
    }
}
API(void, glUniformMatrix4fv, (GLint location, GLsizei count, GLboolean transpose, const GLfloat *values)) {
    if (!gd_api_state_change())
        return;
    if (count < 0) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    if (!transpose || !count || location < 0) {
        glUniformMatrix4fv(location, count, GL_FALSE, values);
        return;
    }
    GLfloat *data = transpose_matrix(count, 4, 4, values);
    if (data) {
        glUniformMatrix4fv(location, count, GL_FALSE, data);
        free(data);
    }
}
API(void, glUniformMatrix2x3fv, (GLint location, GLsizei count, GLboolean transpose, const GLfloat *values)) {
    if (!gd_api_state_change())
        return;
    if (count < 0) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    if (!transpose || !count || location < 0) {
        glUniformMatrix2x3fv(location, count, GL_FALSE, values);
        return;
    }
    GLfloat *data = transpose_matrix(count, 2, 3, values);
    if (data) {
        glUniformMatrix2x3fv(location, count, GL_FALSE, data);
        free(data);
    }
}
API(void, glUniformMatrix3x2fv, (GLint location, GLsizei count, GLboolean transpose, const GLfloat *values)) {
    if (!gd_api_state_change())
        return;
    if (count < 0) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    if (!transpose || !count || location < 0) {
        glUniformMatrix3x2fv(location, count, GL_FALSE, values);
        return;
    }
    GLfloat *data = transpose_matrix(count, 3, 2, values);
    if (data) {
        glUniformMatrix3x2fv(location, count, GL_FALSE, data);
        free(data);
    }
}
API(void, glUniformMatrix2x4fv, (GLint location, GLsizei count, GLboolean transpose, const GLfloat *values)) {
    if (!gd_api_state_change())
        return;
    if (count < 0) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    if (!transpose || !count || location < 0) {
        glUniformMatrix2x4fv(location, count, GL_FALSE, values);
        return;
    }
    GLfloat *data = transpose_matrix(count, 2, 4, values);
    if (data) {
        glUniformMatrix2x4fv(location, count, GL_FALSE, data);
        free(data);
    }
}
API(void, glUniformMatrix4x2fv, (GLint location, GLsizei count, GLboolean transpose, const GLfloat *values)) {
    if (!gd_api_state_change())
        return;
    if (count < 0) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    if (!transpose || !count || location < 0) {
        glUniformMatrix4x2fv(location, count, GL_FALSE, values);
        return;
    }
    GLfloat *data = transpose_matrix(count, 4, 2, values);
    if (data) {
        glUniformMatrix4x2fv(location, count, GL_FALSE, data);
        free(data);
    }
}
API(void, glUniformMatrix3x4fv, (GLint location, GLsizei count, GLboolean transpose, const GLfloat *values)) {
    if (!gd_api_state_change())
        return;
    if (count < 0) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    if (!transpose || !count || location < 0) {
        glUniformMatrix3x4fv(location, count, GL_FALSE, values);
        return;
    }
    GLfloat *data = transpose_matrix(count, 3, 4, values);
    if (data) {
        glUniformMatrix3x4fv(location, count, GL_FALSE, data);
        free(data);
    }
}
API(void, glUniformMatrix4x3fv, (GLint location, GLsizei count, GLboolean transpose, const GLfloat *values)) {
    if (!gd_api_state_change())
        return;
    if (count < 0) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    if (!transpose || !count || location < 0) {
        glUniformMatrix4x3fv(location, count, GL_FALSE, values);
        return;
    }
    GLfloat *data = transpose_matrix(count, 4, 3, values);
    if (data) {
        glUniformMatrix4x3fv(location, count, GL_FALSE, data);
        free(data);
    }
}
