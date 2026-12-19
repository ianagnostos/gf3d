#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(binding = 0) uniform UniformBufferObject
{
    mat4    model;
    mat4    view;
    mat4    proj;
    vec4    color;
    vec4    ambient;
    vec4    lightPos[8];
    vec4    lightColor[8];
    float   lightCount;
    vec3    padding;
    vec3    padding2;
} ubo;

layout(binding = 1) uniform sampler2D texSampler;

layout(location = 0) in vec2 inUV ;
layout(location = 1) in vec4 inNormal;
layout(location = 2) in vec4 inColorMod;
layout(location = 3) in vec3 FragPos;

layout(location = 0) out vec4 outColor;

void main()
{ 
	vec4 texColor = texture(texSampler, inUV);
	vec3 normal = normalize(inNormal.xyz);
	vec3 lighting = ubo.ambient.rgb;

	for (int i = 0; i < int(ubo.lightCount.x); i++)
	{
		vec3 lightDir = normalize(ubo.lightPos[i].xyz - FragPos);
		float diff = max(dot(normal, lightDir), 0.0);
		lighting += ubo.lightColor[i].rgb * ubo.lightColor[i].w * diff;
	}

	vec3 result = lighting * texColor.rgb * inColorMod.rgb;
	outColor = vec4(result, texColor.a * inColorMod.a);
}