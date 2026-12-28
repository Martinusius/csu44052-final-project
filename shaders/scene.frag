#version 330 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec4 lightPovCoords;

out vec3 finalColor;

uniform int material;
uniform vec3 moonDirection;
uniform vec3 objectPosition;
uniform vec3 objectScale;
uniform vec3 cameraPosition;
uniform sampler2D depthMap;
uniform sampler2D snowTexture;
uniform sampler2D villageTexture;

const int SNOW = 0;
const int WALL = 1;
const int ROOF = 2;
const int TREE = 3;
const int ICE = 4;
const int SKY = 5;

const vec3 moonColor = vec3(0.55, 0.68, 1.0);
const vec3 iceColor = vec3(0.10, 0.17, 0.26);
const vec3 redPaint = vec3(0.93, 0.18, 0.13);
const vec3 brownPaint = vec3(0.83, 0.54, 0.30);
const vec3 windowColor = vec3(2.4, 1.35, 0.55);
const vec3 horizonColor = vec3(0.1, 0.19, 0.42);
const vec3 zenithColor = vec3(0.03, 0.06, 0.16);

const float snowTiling = 0.2;
const float plankTiling = 0.4;
const float windowHalfWidth = 0.15;
const float windowHalfHeight = 0.3;
const float starGrid = 300.0;
const float starChance = 0.003;
const float moonEdge = 0.9993;
const float fogDistance = 110.0;
const float minReflection = 0.4;

vec3 getAlbedo(int mat, vec3 p, vec3 n, vec3 position, vec3 scale) {
	vec3 local = p - position;
	vec3 snow = texture(snowTexture, p.xz * snowTiling).rgb;

	if (mat == TREE) {
		float layer = fract(local.y / scale.y / 0.22); 
		if (layer < 0.15) return snow;
		return vec3(0.02, 0.10, 0.04) * (1.0 - 0.6 * layer);
	}
	if (mat == ROOF && n.y > 0.05) return snow;
	if (mat == ROOF && n.y < -0.5) return vec3(0.15, 0.1, 0.07);
	if (mat == SNOW) {
		return snow;
	}

	if (mat == ICE) return iceColor;

	float planks = texture(villageTexture, vec2(p.x + p.z, p.y) * plankTiling).g;
	return mix(redPaint, brownPaint, fract(position.x)) * planks;
}

bool isWindow(vec3 p, vec3 position, vec3 scale) {
	vec3 local = (p - position) / scale;
	float along = fract(local.x + local.z);
	return abs(along - 0.5) < windowHalfWidth && abs(local.y) < windowHalfHeight;
}

float random(vec3 p) {
	return fract(sin(dot(p, vec3(12.9898, 78.233, 37.719))) * 43758.5453);
}

vec3 skyGradient(vec3 dir) {
	vec3 sky = mix(horizonColor, zenithColor, smoothstep(0.0, 0.6, dir.y));
	float moonGlow = pow(max(dot(dir, moonDirection), 0.0), 6.0);
	return sky + 0.25 * moonGlow * moonColor;
}

vec3 skyColor(vec3 dir) {
	float star = random(floor(dir * starGrid)) < starChance ? 1.0 : 0.0;
	float starFade = smoothstep(0.0, 0.3, dir.y);
	float moon = smoothstep(moonEdge, moonEdge + 0.0002, dot(dir, moonDirection));
	return skyGradient(dir) + star * starFade + 3.0 * moon;
}

vec3 shade(vec3 albedo, vec3 n, float shadow) {
	float NdotL = max(dot(n, moonDirection), 0.0);
	vec3 ambient = mix(moonColor * 0.2, vec3(0.09, 0.15, 0.36), 0.5 + 0.5 * n.y);
	vec3 light = moonColor * 0.8 * NdotL * shadow + ambient;

	return albedo * light;
}

vec3 addFog(vec3 color, vec3 toSurface) {
	float fog = smoothstep(0.0, fogDistance, length(toSurface));
	return mix(color, skyGradient(normalize(toSurface)), fog);
}

void main() {
	if (material == SKY) {
		finalColor = skyColor(normalize(worldPosition - cameraPosition));
		return;
	}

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
	if (material == WALL && isWindow(worldPosition, objectPosition, objectScale)) color = windowColor;

	if (material == ICE) {
		vec3 viewDir = normalize(worldPosition - cameraPosition);
		float fresnel = pow(1.0 - max(dot(-viewDir, n), 0.0), 5.0);
		color = mix(color, skyColor(reflect(viewDir, n)), mix(minReflection, 1.0, fresnel));
	}

	finalColor = addFog(color, worldPosition - cameraPosition);
}
