#version 330 core

in vec2 uv;

out vec3 finalColor;

uniform sampler2D sceneTexture;
uniform sampler2D bloomTexture;
uniform sampler2D occlusionTexture;

const float bloomStrength = 0.8;
const float exposure = 0.5;

vec3 toneMapACES(vec3 color) {
	return clamp(color * (2.51 * color + 0.03) / (color * (2.43 * color + 0.59) + 0.14), 0.0, 1.0);
}

void main() {
	vec3 color = texture(sceneTexture, uv).rgb;

	color *= texture(occlusionTexture, uv).r;
	color += texture(bloomTexture, uv).rgb * bloomStrength;

	finalColor = pow(toneMapACES(color * exposure), vec3(1.0 / 2.2));
}
