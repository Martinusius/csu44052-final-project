#version 330 core

layout(location = 0) in vec3 vertexPosition;

uniform mat4 VP;
uniform vec3 cameraPosition;
uniform float time;

const float areaSize = 40.0;
const float fallSpeed = 1.5;
const float flakeSize = 40.0;
const float maxFlakeSize = 6.0;

void main() {
	vec3 position = vertexPosition * areaSize;
	position.y -= time * fallSpeed;

	vec3 areaStart = cameraPosition - areaSize / 2.0;
	position = areaStart + mod(position - areaStart, areaSize);

	gl_Position = VP * vec4(position, 1.0);
	gl_PointSize = min(flakeSize / gl_Position.w, maxFlakeSize);
}
