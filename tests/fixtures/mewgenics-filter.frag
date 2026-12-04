#version 320 es
#define GD_ARB_sample_shading 1
precision highp float;
precision highp int;
precision highp sampler2D;
precision highp sampler3D;
precision highp samplerCube;
precision highp sampler2DArray;
precision highp samplerCubeArray;
precision highp sampler2DShadow;
precision highp samplerCubeShadow;
precision highp sampler2DArrayShadow;
precision highp samplerCubeArrayShadow;
precision highp isampler2D;
precision highp isampler3D;
precision highp isamplerCube;
precision highp isampler2DArray;
precision highp isamplerCubeArray;
precision highp usampler2D;
precision highp usampler3D;
precision highp usamplerCube;
precision highp usampler2DArray;
precision highp usamplerCubeArray;
precision highp sampler2DMS;
precision highp isampler2DMS;
precision highp usampler2DMS;
precision highp sampler2DMSArray;
precision highp isampler2DMSArray;
precision highp usampler2DMSArray;
precision highp samplerBuffer;
precision highp isamplerBuffer;
precision highp usamplerBuffer;
uniform sampler2D framebuf;
struct vertex {
vec4 color;
vec4 texcoord;
vec2 screencoord;
}
;
in vertex v;
layout(location = 0) out vec4 frag_color;
void main() {
ivec2 isize = textureSize(framebuf, 0);
vec2 pxcoord = v.texcoord.xy * textureSize(framebuf, 0);
vec2 deriv = vec2(dFdx(pxcoord.x), dFdy(pxcoord.y));
vec2 xrange = vec2(pxcoord.x - deriv.x * .5, pxcoord.x + deriv.x * .5);
vec2 yrange = vec2(pxcoord.y - deriv.y * .5, pxcoord.y + deriv.y * .5);
ivec2 ixr = ivec2(floor(xrange.x), ceil(xrange.y));
ivec2 iyr = ivec2(floor(yrange.x), ceil(yrange.y));
vec3 accum = vec3(0, 0, 0);
vec2 pixel_intersection_x = vec2((float(1) -(xrange.x - float(ixr.x))), xrange.y -float((ixr.y - 1)));
vec2 pixel_intersection_y = vec2((float(1) -(yrange.x - float(iyr.x))), yrange.y -float((iyr.y - 1)));
int x = ixr.x;
{
float portion_x = pixel_intersection_x.x;
int y = iyr.x;
float portion = portion_x * pixel_intersection_y.x;
accum +=(texelFetch(framebuf, ivec2(x, y), 0).rgb) * portion;
for(y = y + 1; y < iyr.y - 1; y ++) {
accum +=(texelFetch(framebuf, ivec2(x, y), 0).rgb) * portion_x;
}
portion = portion_x * pixel_intersection_y.y;
accum +=(texelFetch(framebuf, ivec2(x, y), 0).rgb) * portion;
}
for(x = x + 1; x < ixr.y - 1; x ++) {
int y = iyr.x;
float portion = pixel_intersection_y.x;
accum +=(texelFetch(framebuf, ivec2(x, y), 0).rgb) * portion;
for(y = y + 1; y < iyr.y - 1; y ++) {
accum +=(texelFetch(framebuf, ivec2(x, y), 0).rgb);
}
portion = pixel_intersection_y.y;
accum +=(texelFetch(framebuf, ivec2(x, y), 0).rgb) * portion;
}
{
float portion_x = pixel_intersection_x.y;
int y = iyr.x;
float portion = portion_x * pixel_intersection_y.x;
accum +=(texelFetch(framebuf, ivec2(x, y), 0).rgb) * portion;
for(y = y + 1; y < iyr.y - 1; y ++) {
accum +=(texelFetch(framebuf, ivec2(x, y), 0).rgb) * portion_x;
}
portion = portion_x * pixel_intersection_y.y;
accum +=(texelFetch(framebuf, ivec2(x, y), 0).rgb) * portion;
}
float accum_sum = deriv.x * deriv.y;
frag_color = vec4(((accum / accum_sum)), 1);
}
