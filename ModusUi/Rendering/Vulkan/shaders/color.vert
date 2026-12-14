#version 450

layout(location = 0) in vec2 inPosition;
layout(location = 1) in vec2 inUv;
layout(location = 2) in vec4 inColor;

layout(push_constant) uniform PushConstants {
    vec2 Size;
} Push;

layout(location = 0) out vec2 fragmentUv;
layout(location = 1) out vec4 fragmentColor;

void main() {
    fragmentUv = inUv;
    fragmentColor = inColor;
    float x = inPosition.x / Push.Size.x * 2.0 - 1.0;
    float y = 1.0 - inPosition.y / Push.Size.y * 2.0;
    gl_Position = vec4(x, y, 0.0, 1.0);
}
