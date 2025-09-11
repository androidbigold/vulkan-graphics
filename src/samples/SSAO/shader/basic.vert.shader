#version 460
#pragma shader_stage(vertex)

layout(location = 0) in vec3 i_Position;
layout(location = 1) in vec3 i_Normal;
layout(location = 0) out vec3 o_Normal;

layout(binding = 0) uniform descriptorConstants {
    mat4 proj;
    mat4 view;
    mat4 model;
};

void main() {
    gl_Position = proj * view * model * vec4(i_Position, 1.0);
    o_Normal = i_Normal;
}