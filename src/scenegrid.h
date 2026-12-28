#ifndef _SCENEGRID_H_
#define _SCENEGRID_H_

#include <vector>
#include <glad/gl.h>
#include <glm/glm.hpp>

#include "world.h"

const int GRID_SIZE = 32;
const int GRID_RADIUS = GRID_SIZE / 2 - 1;
const int LIGHT_TEXEL = MAX_OBJECTS * 2;
const int TEXELS_PER_CELL = LIGHT_TEXEL + 2;
const int GRID_WIDTH = GRID_SIZE * TEXELS_PER_CELL;

void updateSceneGrid(int textureUnit, glm::vec2 center) {
	std::vector<glm::vec4> texels(GRID_WIDTH * GRID_SIZE);

	forEachCell(center.x, center.y, GRID_RADIUS, [&](int cellX, int cellZ, const Cell &cell) {
		int column = cellX & (GRID_SIZE - 1);
		int row = cellZ & (GRID_SIZE - 1);
		glm::vec4 *cellTexels = &texels[row * GRID_WIDTH + column * TEXELS_PER_CELL];

		for (int i = 0; i < cell.count; ++i) {
			cellTexels[i * 2] = glm::vec4(cell.objects[i].position, cell.objects[i].mesh->shape);
			cellTexels[i * 2 + 1] = glm::vec4(cell.objects[i].scale, cell.objects[i].material);
		}

		cellTexels[LIGHT_TEXEL] = glm::vec4(cell.light.position, 0.0f);
		cellTexels[LIGHT_TEXEL + 1] = glm::vec4(cell.light.color, 0.0f);
	});

	glActiveTexture(GL_TEXTURE0 + textureUnit);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GRID_WIDTH, GRID_SIZE, GL_RGBA, GL_FLOAT, texels.data());
	glActiveTexture(GL_TEXTURE0);
}

#endif
