#version 330 core

out vec3 finalColor;

const vec3 snowColor = vec3(0.6, 0.7, 0.9);

void main() {
	if (length(gl_PointCoord - 0.5) > 0.5) discard;
	finalColor = snowColor;
}
