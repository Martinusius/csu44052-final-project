#version 330 core

in vec2 uv;

out float occlusion;

uniform sampler2D depthTexture;
uniform mat4 projection;
uniform mat4 inverseProjection;

const int sampleCount = 16;
const float sampleRadius = 0.8;
const float minDepthDifference = 0.05;
const float occlusionStrength = 2.0;
const float occlusionDistance = 60.0;

float random(vec3 p) {
	return fract(sin(dot(p, vec3(12.9898, 78.233, 37.719))) * 43758.5453);
}

vec3 viewPosition(vec2 uv) {
	vec4 position = inverseProjection * vec4(vec3(uv, texture(depthTexture, uv).r) * 2.0 - 1.0, 1.0);
	return position.xyz / position.w;
}

void main() {
	vec3 position = viewPosition(uv);
	vec2 pixelSize = 1.0 / textureSize(depthTexture, 0);
	vec3 right = viewPosition(uv + vec2(pixelSize.x, 0.0)) - position;
	vec3 up = viewPosition(uv + vec2(0.0, pixelSize.y)) - position;
	vec3 normal = normalize(cross(right, up));
	int hidden = 0;

	for (int i = 0; i < sampleCount; ++i) {
		vec3 seed = vec3(gl_FragCoord.xy, i);
		vec3 offset = vec3(random(seed), random(seed + 0.3), random(seed + 0.6)) * 2.0 - 1.0;
		vec3 point = position + offset * sign(dot(offset, normal)) * sampleRadius;

		vec4 screen = projection * vec4(point, 1.0);
		float surfaceZ = viewPosition(screen.xy / screen.w * 0.5 + 0.5).z;

		if (surfaceZ > point.z + minDepthDifference && surfaceZ < position.z + sampleRadius) {
			hidden++;
		}
	}

	float visible = pow(1.0 - float(hidden) / sampleCount, occlusionStrength);
	occlusion = mix(visible, 1.0, smoothstep(0.0, occlusionDistance, -position.z));
}
