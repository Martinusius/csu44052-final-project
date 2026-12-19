#version 330 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec4 lightPovCoords;

out vec3 finalColor;

uniform vec3 lightPosition;
uniform vec3 lightIntensity;
uniform sampler2D depthMap;

void main() {
	// Lighting
	vec3 lightDir = lightPosition - worldPosition;
	float lightDist = dot(lightDir, lightDir);
	lightDir = normalize(lightDir);
	float NdotL = clamp(dot(lightDir, worldNormal), 0.0, 1.0);

	vec3 lightCoords = lightPovCoords.xyz / lightPovCoords.w;
	float shadow = 1.0;
	if (NdotL > 0.0 && abs(lightCoords.x) <= 1.0 && abs(lightCoords.y) <= 1.0 && abs(lightCoords.z) <= 1.0) {
		float depth = lightCoords.z * 0.5 + 0.5;
		vec2 depthUV = lightCoords.xy * 0.5 + 0.5;
		float existingDepth = texture(depthMap, depthUV).r;
		shadow = (depth >= existingDepth + 1e-3) ? 0.2 : 1.0;
	}

	vec3 v = lightIntensity * NdotL * shadow / lightDist;

	// Tone mapping
	v = v / (1.0 + v);

	// Gamma correction
	finalColor = pow(v, vec3(1.0 / 2.2));
}
