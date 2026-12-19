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
		
		vec3 lightVec = ubo.lightPos[i].xyz - FragPos;
		float dist = length(lightVec);
		vec3 lightDir = normalize(lightVec);

		float radius = ubo.lightPos[i].w; 
		float attenuation = clamp(1.0 - (dist / radius), 0.0, 1.0);
		attenuation *= attenuation;
		float diff = dot(normal, lightDir) * 0.5 + 0.5;
		diff = diff * diff;
		lighting += ubo.lightColor[i].rgb * ubo.lightColor[i].w * diff * attenuation;
	}

	vec3 result = lighting * texColor.rgb * inColorMod.rgb;
	result = mix(result, vec3(1.0), 0.15);
	outColor = vec4(result, texColor.a * inColorMod.a);
}