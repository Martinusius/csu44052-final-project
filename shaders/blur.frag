#version 330 core

in vec2 uv;

out vec3 blurred;

uniform sampler2D image;
uniform vec2 direction;
uniform float blurSize;

void main() {
	vec2 pixelStep = direction / textureSize(image, 0);
	int radius = int(blurSize * 2.0);
	vec3 sum = vec3(0.0);
	float totalWeight = 0.0;

	for (int i = -radius; i <= radius; ++i) {
		float weight = exp(-i * i / (2.0 * blurSize * blurSize));
		sum += texture(image, uv + pixelStep * i).rgb * weight;
		totalWeight += weight;
	}

	blurred = sum / totalWeight;
}
