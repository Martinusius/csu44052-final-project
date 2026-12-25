#ifndef _WORLD_H_
#define _WORLD_H_

#include <glm/glm.hpp>
#include "mesh.h"

Mesh box, roof, tree;

enum Material {
	SNOW,
	WALL,
	ROOF,
	TREE
};

struct Object {
	const Mesh *mesh;
	Material material;
	glm::vec3 position;
	glm::vec3 scale;
};

#endif
