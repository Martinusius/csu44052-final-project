#ifndef _WORLD_H_
#define _WORLD_H_

#include <glm/glm.hpp>

enum Material {
	SNOW,
	WALL
};

struct Shape {
	Material material;
	glm::vec3 center;
	glm::vec3 half;
};

#endif
