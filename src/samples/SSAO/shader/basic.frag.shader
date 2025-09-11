#version 460
#pragma shader_stage(fragment)

layout(location = 0) in vec3 i_Normal;
layout(location = 0) out vec4 o_Color;

void main() {
    o_Color = vec4(1.0, 0.0, 0.0, 1.0);
}