#version 330 core
layout (location = 0) in vec2 aPos;
uniform vec3 uCol0;
uniform vec3 uCol1;
uniform vec3 uCol2;
uniform float uAspectX;
out vec2 vTexCoord;
void main() {
    mat3 trans = mat3(uCol0, uCol1, uCol2);
    vec3 transformedPos = trans * vec3(aPos, 1.0);
    transformedPos.x /= uAspectX;
    gl_Position = vec4(transformedPos.xy, 0.0, 1.0);
    vTexCoord = vec2(aPos.x * 0.5 + 0.5, 1.0 - (aPos.y * 0.5 + 0.5));
}