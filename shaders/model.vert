#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(binding = 0) uniform UniformBufferObject
{
    mat4    model;
    mat4    view;
    mat4    proj;
    vec4    color;
    vec4    ambient;
    vec4    lightPos[16];
    vec4    lightColor[16];
    float   lightCount;
    vec3    padding;
    vec4    padding2;
} ubo;

out gl_PerVertex
{
    vec4 gl_Position;
};

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;

layout(location = 0) out vec2 outUV;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outColorMod;
layout(location = 3) out vec3 FragPos;


void main()
{
    outColorMod = ubo.color;
    outUV = inUV;
    gl_Position = ubo.proj * ubo.view * ubo.model * vec4(inPosition,1.0);

    FragPos = vec3(ubo.model * vec4(inPosition, 1.0));

    outNormal = vec4(normalize(mat3(transpose(inverse(ubo.model))) * inNormal), 0.0);
}
