#version 330 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec4 lightPovCoords;
in vec2 uv;

out vec3 finalColor;

uniform vec3 moonDirection;
uniform sampler2D depthMap;
uniform sampler2D textureSampler;

const vec3 moonColor = vec3(0.93, 1.08, 1.5);
const vec3 ambientColor = vec3(0.2, 0.27, 0.45);

void main() {
	// Lighting
	float NdotL = clamp(dot(moonDirection, worldNormal), 0.0, 1.0);

	vec3 lightCoords = lightPovCoords.xyz / lightPovCoords.w;
	float shadow = 1.0;
	if (NdotL > 0.0 && abs(lightCoords.x) <= 1.0 && abs(lightCoords.y) <= 1.0 && abs(lightCoords.z) <= 1.0) {
		float depth = lightCoords.z * 0.5 + 0.5;
		vec2 depthUV = lightCoords.xy * 0.5 + 0.5;
		float existingDepth = texture(depthMap, depthUV).r;
		shadow = (depth >= existingDepth + 1e-3) ? 0.2 : 1.0;
	}

	vec3 v = texture(textureSampler, uv).rgb * (moonColor * NdotL * shadow + ambientColor);

	// Tone mapping
	v = v / (1.0 + v);

	// Gamma correction
	finalColor = pow(v, vec3(1.0 / 2.2));
}
