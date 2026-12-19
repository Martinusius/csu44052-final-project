#version 330 core

in vec3 color;
in vec3 worldPosition;
in vec3 worldNormal;
in vec4 lightPovCoords;

out vec3 finalColor;

uniform vec3 lightPosition;
uniform vec3 lightIntensity;
uniform sampler2D depthMap;

#define PI 3.14159265359
#define GAMMA 2.2

void main() {
	// finalColor = color;

	// TODO: lighting, tone mapping, gamma correction
	vec3 N = normalize(worldNormal);
	vec3 L = normalize(lightPosition - worldPosition);

	float NdotL = max(dot(N, L), 0.0);
	float distance = length(lightPosition - worldPosition);

	vec3 lightCoords = lightPovCoords.xyz / lightPovCoords.w;
	float shadow = 1.0;
	if (NdotL > 0.0 && abs(lightCoords.x) <= 1.0 && abs(lightCoords.y) <= 1.0 && abs(lightCoords.z) <= 1.0) {
		float depth = lightCoords.z * 0.5 + 0.5;
		vec2 depthUV = lightCoords.xy * 0.5 + 0.5;
		float existingDepth = texture(depthMap, depthUV).r;
		shadow = (depth >= existingDepth + 1e-3) ? 0.2 : 1.0;
	}

	finalColor = color * lightIntensity / (distance * distance) * NdotL * shadow;
	finalColor = finalColor / (finalColor + vec3(1.0));
	finalColor = pow(finalColor, vec3(1.0 / GAMMA)); // The instructions say c^gamma instead of c^(1/gamma) but that doesn't seem right.
}
