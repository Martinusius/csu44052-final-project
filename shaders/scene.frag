#version 330 core

in vec3 worldPosition;
in vec3 worldNormal;

out vec3 finalColor;

uniform int material;
uniform vec3 moonDirection;

const int SNOW = 0;
const int WALL = 1;

const vec3 moonColor = vec3(0.55, 0.68, 1.0);

vec3 getAlbedo(int mat) {
	if (mat == SNOW) {
		return vec3(0.8, 0.85, 0.9);
	}
	return vec3(0.4, 0.09, 0.07);
}

vec3 shade(vec3 albedo, vec3 n) {
	float NdotL = max(dot(n, moonDirection), 0.0);
	vec3 ambient = mix(moonColor * 0.2, vec3(0.09, 0.15, 0.36), 0.5 + 0.5 * n.y);
	vec3 light = moonColor * 0.8 * NdotL + ambient;

	return albedo * light;
}

vec3 toneMap(vec3 color) {
	return pow(color / (1.0 + color), vec3(1.0 / 2.2));
}

void main() {
	vec3 n = normalize(worldNormal);

	vec3 color = shade(getAlbedo(material), n);

	finalColor = toneMap(color);
}
