#ifndef _WORLD_H_
#define _WORLD_H_

#include <functional>
#include <glm/glm.hpp>
#include "mesh.h"
#include "rng.h"

const float CELL_SIZE = 8.0f;
const float CELLS_PER_BLOCK = 4.0f;
const float BLOCK_SIZE = CELL_SIZE * CELLS_PER_BLOCK;
const float HILL_HEIGHT = 4.0f;
const int MAX_OBJECTS = 2;

const float VILLAGE_CHANCE = 0.65f;
const float HOUSE_CHANCE = 0.75f;
const float POND_CHANCE = 0.1f;
const float EMPTY_CHANCE = 0.1f;
const Range CELL_OFFSET = { -1.0f, 1.0f };

const Range HOUSE_HALF_SIZE = { 1.6f, 2.5f };
const Range WALL_HALF_HEIGHT = { 0.9f, 1.4f };
const Range ROOF_HEIGHT = { 1.3f, 2.2f };
const float ROOF_OVERHANG = 0.25f;

const Range POND_RADIUS = { 2.0f, 2.8f };
const float POND_HEIGHT = 0.04f;

const Range TREE_RADIUS = { 0.9f, 1.4f };
const Range TREE_HEIGHT = { 3.0f, 5.5f };
const float TREE_DEPTH_IN_SNOW = 0.3f;
const glm::vec3 TREE_OFFSETS[] = { glm::vec3(-1.4f, 0.0f, 1.2f), glm::vec3(1.4f, 0.0f, -1.3f) };

const float LAMP_CHANCE = 0.3f;
const float LAMP_HEIGHT = 2.4f;
const float LAMP_HALF_SIZE = 0.16f;
const float LAMP_POST_HALF_WIDTH = 0.06f;
const glm::vec3 LAMP_OFFSET(3.0f, 0.0f, 3.0f);
const glm::vec3 LAMP_LIGHT(1.4f, 0.9f, 0.4f);

const glm::vec3 CHRISTMAS_TREE_SCALE(2.6f, 7.5f, 2.6f);
const glm::vec3 STAR_OFFSET(0.0f, 7.5f, 0.0f);
const glm::vec3 STAR_SCALE(0.6f);

Mesh box, roof, rotatedRoof, tree, star, disc;

enum Material {
	SNOW,
	WALL,
	ROOF,
	TREE,
	ICE,
	SKY,
	METAL,
	LAMP,
	CHRISTMAS_TREE
};

enum BlockType {
	FOREST,
	VILLAGE
};

struct Object {
	const Mesh *mesh;
	Material material;
	glm::vec3 position;
	glm::vec3 scale;
};

struct Light {
	glm::vec3 position;
	glm::vec3 color;
};

struct Cell {
	int count = 0;
	Object objects[MAX_OBJECTS];
	Light light = { glm::vec3(0.0f), glm::vec3(0.0f) };

	void add(const Mesh *mesh, Material material, glm::vec3 position, glm::vec3 scale) {
		objects[count++] = { mesh, material, position, scale };
	}
};

int cellIndex(float x) {
	return std::floor(x / CELL_SIZE);
}

int blockIndex(int cell) {
	return std::floor(cell / CELLS_PER_BLOCK);
}

BlockType blockType(int blockX, int blockZ) {
	Rng rng(blockX, blockZ);

	return rng.chance(VILLAGE_CHANCE) ? VILLAGE : FOREST;
}

float terrainHeight(float x, float z) {
	float blockX = x / BLOCK_SIZE;
	float blockZ = z / BLOCK_SIZE;

	if (blockType(std::floor(blockX), std::floor(blockZ)) != FOREST) {
		return 0.0f;
	}

	float hill = std::sin(blockX * glm::pi<float>()) * std::sin(blockZ * glm::pi<float>());
	return HILL_HEIGHT * hill * hill;
}

void addHouse(Cell &cell, glm::vec3 center, Rng &rng) {
	float halfWidth = rng.range(HOUSE_HALF_SIZE);
	float halfDepth = rng.range(HOUSE_HALF_SIZE);

	float wallHalfHeight = rng.range(WALL_HALF_HEIGHT);
	float wallHeight = wallHalfHeight * 2.0f;

	float roofHeight = rng.range(ROOF_HEIGHT);
	float roofHalfHeight = roofHeight * 0.5f;

	const Mesh *roofMesh = halfWidth < halfDepth ? &rotatedRoof : &roof;

	cell.add(&box, WALL,
			 center + glm::vec3(0.0f, wallHalfHeight, 0.0f),
			 glm::vec3(halfWidth, wallHalfHeight, halfDepth));

	cell.add(roofMesh, ROOF,
			 center + glm::vec3(0.0f, wallHeight + roofHalfHeight, 0.0f),
			 glm::vec3(halfWidth + ROOF_OVERHANG, roofHalfHeight, halfDepth + ROOF_OVERHANG));
}

void addPond(Cell &cell, glm::vec3 center, Rng &rng) {
	float radius = rng.range(POND_RADIUS);

	cell.add(&disc, ICE, center + glm::vec3(0.0f, POND_HEIGHT, 0.0f), glm::vec3(radius, 1.0f, radius));
}

void addTrees(Cell &cell, glm::vec3 center, Rng &rng) {
	for (glm::vec3 offset : TREE_OFFSETS) {
		float radius = rng.range(TREE_RADIUS);
		float height = rng.range(TREE_HEIGHT);
		glm::vec3 position = center + offset;
		position.y = terrainHeight(position.x, position.z) - TREE_DEPTH_IN_SNOW;

		cell.add(&tree, TREE, position, glm::vec3(radius, height, radius));
	}
}

void addStreetLamp(Cell &cell, glm::vec3 center) {
	glm::vec3 base = center + LAMP_OFFSET;
	glm::vec3 lampPosition = base + glm::vec3(0.0f, LAMP_HEIGHT, 0.0f);
	float halfHeight = LAMP_HEIGHT * 0.5f;

	cell.add(&box, METAL, base + glm::vec3(0.0f, halfHeight, 0.0f), glm::vec3(LAMP_POST_HALF_WIDTH, halfHeight, LAMP_POST_HALF_WIDTH));
	cell.add(&box, LAMP, lampPosition, glm::vec3(LAMP_HALF_SIZE));
	cell.light = { lampPosition, LAMP_LIGHT };
}

Cell cellAt(int cellX, int cellZ) {
	Cell cell;

	int blockX = blockIndex(cellX);
	int blockZ = blockIndex(cellZ);

	int localX = cellX - blockX * CELLS_PER_BLOCK;
	int localZ = cellZ - blockZ * CELLS_PER_BLOCK;

	BlockType type = blockType(blockX, blockZ);
	bool isVillage = type != FOREST;

	Rng rng(cellX, cellZ);
	float random = rng.range(0.0f, 1.0f);

	glm::vec3 cellCenter((cellX + 0.5f) * CELL_SIZE, 0.0f, (cellZ + 0.5f) * CELL_SIZE);

	if (localX == CELLS_PER_BLOCK - 1 || localZ == CELLS_PER_BLOCK - 1) {
		if (isVillage && random < LAMP_CHANCE) {
			addStreetLamp(cell, cellCenter);
		}
		return cell;
	}

	glm::vec3 center = cellCenter + glm::vec3(rng.range(CELL_OFFSET), 0.0f, rng.range(CELL_OFFSET));

	if (isVillage && localX == 1 && localZ == 1) {
		cell.add(&tree, CHRISTMAS_TREE, cellCenter, CHRISTMAS_TREE_SCALE);
		cell.add(&star, LAMP, cellCenter + STAR_OFFSET, STAR_SCALE);
	} else if (isVillage && random < HOUSE_CHANCE) {
		addHouse(cell, center, rng);
	} else if (isVillage && random < HOUSE_CHANCE + POND_CHANCE) {
		addPond(cell, center, rng);
	} else if (random < 1.0f - EMPTY_CHANCE) {
		addTrees(cell, center, rng);
	}

	return cell;
}

void forEachCell(float centerX, float centerZ, int radius, std::function<void(int, int, const Cell &)> action) {
	int centerCellX = cellIndex(centerX);
	int centerCellZ = cellIndex(centerZ);

	for (int cellX = centerCellX - radius; cellX <= centerCellX + radius; ++cellX) {
		for (int cellZ = centerCellZ - radius; cellZ <= centerCellZ + radius; ++cellZ) {
			action(cellX, cellZ, cellAt(cellX, cellZ));
		}
	}
}

#endif
