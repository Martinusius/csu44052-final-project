#version 330 core

layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;

out vec3 worldPosition;
out vec3 worldNormal;

uniform mat4 MVP;
uniform mat4 modelMatrix;

void main() {
	gl_Position = MVP * vec4(vertexPosition, 1.0);
	worldPosition = (modelMatrix * vec4(vertexPosition, 1.0)).xyz;
	worldNormal = transpose(inverse(mat3(modelMatrix))) * vertexNormal;
}
