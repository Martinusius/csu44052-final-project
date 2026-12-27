#version 330 core

// Input
layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;
layout(location = 2) in vec2 vertexUV;
layout(location = 3) in vec4 jointIndices;
layout(location = 4) in vec4 skinWeights;

// Output data, to be interpolated for each fragment
out vec3 worldPosition;
out vec3 worldNormal;
out vec4 lightPovCoords;
out vec2 uv;

uniform mat4 MVP;
uniform mat4 lightMVP;
uniform mat4 modelMatrix;
uniform mat4 jointMatrices[32];

void main() {
	// Transform vertex
	mat4 skinMatrix =
		skinWeights.x * jointMatrices[int(jointIndices.x)] +
		skinWeights.y * jointMatrices[int(jointIndices.y)] +
		skinWeights.z * jointMatrices[int(jointIndices.z)] +
		skinWeights.w * jointMatrices[int(jointIndices.w)];

	vec4 position = skinMatrix * vec4(vertexPosition, 1.0);
	vec3 normal = mat3(skinMatrix) * vertexNormal;

	gl_Position = MVP * position;
	lightPovCoords = lightMVP * position;

	// World-space geometry
	worldPosition = (modelMatrix * position).xyz;
	worldNormal = normalize(mat3(modelMatrix) * normal);
	uv = vertexUV;
}
