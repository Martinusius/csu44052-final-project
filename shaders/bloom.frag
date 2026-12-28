#version 330 core

in vec2 uv;

out vec3 brightColor;

uniform sampler2D sceneTexture;

const vec3 brightnessWeights = vec3(0.2126, 0.7152, 0.0722);
const float bloomThreshold = 1.0;

void main() {
	vec3 color = texture(sceneTexture, uv).rgb;
	float brightness = dot(color, brightnessWeights);

	brightColor = brightness > bloomThreshold ? color : vec3(0.0);
}
