#ifndef _WORLD_H_
#define _WORLD_H_

#include <glm/glm.hpp>

enum Material {
	SNOW,
	WALL
};

struct Object {
	Material material;
	glm::vec3 position;
	glm::vec3 scale;
};

#endif
