#version 330 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec4 lightPovCoords;

out vec3 finalColor;

uniform int material;
uniform vec3 moonDirection;
uniform vec3 objectPosition;
uniform vec3 objectScale;
uniform sampler2D depthMap;

const int SNOW = 0;
const int WALL = 1;
const int ROOF = 2;
const int TREE = 3;
const int ICE = 4;

const vec3 moonColor = vec3(0.55, 0.68, 1.0);
const vec3 iceColor = vec3(0.10, 0.17, 0.26);

vec3 getAlbedo(int mat, vec3 p, vec3 n, vec3 position, vec3 scale) {
	vec3 local = p - position;
	if (mat == TREE) {
		float layer = fract(local.y / scale.y / 0.22); 
		return vec3(0.02, 0.10, 0.04) * (1.0 - 0.6 * layer);
	}
	if (mat == ROOF && n.y > 0.05) return vec3(0.8, 0.85, 0.9);
	if (mat == ROOF && n.y < -0.5) return vec3(0.15, 0.1, 0.07);
	if (mat == SNOW) {
		return vec3(0.8, 0.85, 0.9);
	}

	if (mat == ICE) return iceColor;

	return vec3(0.4, 0.09, 0.07);
}

vec3 shade(vec3 albedo, vec3 n, float shadow) {
	float NdotL = max(dot(n, moonDirection), 0.0);
	vec3 ambient = mix(moonColor * 0.2, vec3(0.09, 0.15, 0.36), 0.5 + 0.5 * n.y);
	vec3 light = moonColor * 0.8 * NdotL * shadow + ambient;

	return albedo * light;
}

vec3 toneMap(vec3 color) {
	return pow(color / (1.0 + color), vec3(1.0 / 2.2));
}

void main() {
	vec3 n = normalize(worldNormal);
	float NdotL = max(dot(n, moonDirection), 0.0);

	vec3 lightCoords = lightPovCoords.xyz / lightPovCoords.w;
	float shadow = 1.0;
	if (NdotL > 0.0 && abs(lightCoords.x) <= 1.0 && abs(lightCoords.y) <= 1.0 && abs(lightCoords.z) <= 1.0) {
		float depth = lightCoords.z * 0.5 + 0.5;
		vec2 depthUV = lightCoords.xy * 0.5 + 0.5;
		float existingDepth = texture(depthMap, depthUV).r;
		shadow = (depth >= existingDepth + 1e-3) ? 0.2 : 1.0;
	}

	vec3 color = shade(getAlbedo(material, worldPosition, worldNormal, objectPosition, objectScale), n, shadow);

	finalColor = toneMap(color);
}
