#ifndef _MESH_H_
#define _MESH_H_

#include <vector>
#include <utility>
#include <cmath>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <functional>

void addQuad(std::vector<glm::vec3> &triangles, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d) {
	triangles.insert(triangles.end(), { a, b, c, a, c, d });
}

enum Shape {
	SHAPE_NONE,
	SHAPE_BOX,
	SHAPE_ROOF,
	SHAPE_ROTATED_ROOF,
	SHAPE_TREE
};

struct Mesh {
	Shape shape = SHAPE_NONE;
	GLuint vao = 0;
	GLuint vbo;
	GLsizei count;

	void build(const std::vector<glm::vec3> &vertices, glm::vec3 insidePoint) {
		std::vector<glm::vec3> interleaved;
		interleaved.reserve(vertices.size() * 2);

		for (size_t i = 0; i < vertices.size(); i += 3) {
			glm::vec3 a = vertices[i];
			glm::vec3 b = vertices[i + 1];
			glm::vec3 c = vertices[i + 2];
			glm::vec3 normal = glm::normalize(glm::cross(b - a, c - a));
			if (glm::dot(normal, a - insidePoint) < 0.0f) {
				std::swap(b, c);
				normal = -normal;
			}
			interleaved.insert(interleaved.end(), { a, normal, b, normal, c, normal });
		}

		count = vertices.size();
		if (!vao) {
			glGenVertexArrays(1, &vao);
			glGenBuffers(1, &vbo);
		}

		glBindVertexArray(vao);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, interleaved.size() * sizeof(glm::vec3), interleaved.data(), GL_STATIC_DRAW);

		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), 0);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)(3 * sizeof(float)));
	}

	void draw() const {
		glBindVertexArray(vao);
		glDrawArrays(GL_TRIANGLES, 0, count);
	}

	static Mesh box() {
		std::vector<glm::vec3> triangles;
		for (int axis = 0; axis < 3; ++axis) {
			for (float sign = -1.0f; sign <= 1.0f; sign += 2.0f) {
				glm::vec3 normal(0.0f);
				glm::vec3 tangentU(0.0f);
				glm::vec3 tangentV(0.0f);
				normal[axis] = sign;
				tangentU[(axis + 1) % 3] = 1.0f;
				tangentV[(axis + 2) % 3] = 1.0f;
				addQuad(
					triangles,
					normal - tangentU - tangentV,
					normal + tangentU - tangentV,
					normal + tangentU + tangentV,
					normal - tangentU + tangentV);
			}
		}

		Mesh mesh;
		mesh.shape = SHAPE_BOX;
		mesh.build(triangles, glm::vec3(0.0f));
		return mesh;
	}

	static Mesh roof(bool rotated) {
		glm::vec3 backLeft(-1, -1, -1);
		glm::vec3 backRight(1, -1, -1);
		glm::vec3 frontRight(1, -1, 1);
		glm::vec3 frontLeft(-1, -1, 1);
		glm::vec3 topLeft(-1, 1, 0);
		glm::vec3 topRight(1, 1, 0);

		std::vector<glm::vec3> triangles = {
			backLeft, frontLeft, topLeft,
			backRight, frontRight, topRight
		};
		addQuad(triangles, backLeft, backRight, topRight, topLeft);
		addQuad(triangles, frontLeft, frontRight, topRight, topLeft);
		addQuad(triangles, backLeft, backRight, frontRight, frontLeft);

		if (rotated) {
			for (glm::vec3 &vertex : triangles) {
				std::swap(vertex.x, vertex.z);
			}
		}

		Mesh mesh;
		mesh.shape = rotated ? SHAPE_ROTATED_ROOF : SHAPE_ROOF;
		mesh.build(triangles, glm::vec3(0.0f, -0.5f, 0.0f));
		return mesh;
	}

	static Mesh tree() {
		const int layers = 4;
		const int segments = 48;
		const float twoPi = glm::two_pi<float>();

		std::vector<glm::vec3> triangles;
		for (int layer = 0; layer < layers; ++layer) {
			float bottomY = layer * 0.22f;
			float topY = layer == layers - 1 ? 1.0f : bottomY + 0.36f;
			float bottomRadius = 1.0f - bottomY;
			float topRadius = (1.0f - topY) * 0.4f;

			for (int i = 0; i < segments; ++i) {
				float angle0 = i * twoPi / segments;
				float angle1 = (i + 1) * twoPi / segments;

				glm::vec3 bottom0(bottomRadius * std::cos(angle0), bottomY, bottomRadius * std::sin(angle0));
				glm::vec3 bottom1(bottomRadius * std::cos(angle1), bottomY, bottomRadius * std::sin(angle1));
				glm::vec3 top1(topRadius * std::cos(angle1), topY, topRadius * std::sin(angle1));
				glm::vec3 top0(topRadius * std::cos(angle0), topY, topRadius * std::sin(angle0));
				addQuad(triangles, bottom0, bottom1, top1, top0);
			}
		}

		Mesh mesh;
		mesh.shape = SHAPE_TREE;
		mesh.build(triangles, glm::vec3(0.0f, 0.25f, 0.0f));
		return mesh;
	}

	static Mesh star() {
		const float angle = glm::radians(144.0f);
		const glm::vec3 front(0.0f, 0.0f, 0.3f);

		std::vector<glm::vec3> triangles;
		glm::vec3 point(0.0f, 1.0f, 0.0f);

		for (int i = 1; i <= 5; ++i) {
			glm::vec3 nextPoint(std::sin(i * angle), std::cos(i * angle), 0.0f);
			triangles.insert(triangles.end(), { front, point, nextPoint, -front, point, nextPoint });
			point = nextPoint;
		}

		Mesh mesh;
		mesh.build(triangles, glm::vec3(0.0f));
		return mesh;
	}

	static Mesh disc() {
		const int segments = 48;
		const float twoPi = glm::two_pi<float>();

		std::vector<glm::vec3> triangles;

		for (int i = 0; i < segments; ++i) {
			float angle0 = i * twoPi / segments;
			float angle1 = (i + 1) * twoPi / segments;

			glm::vec3 edge0(std::cos(angle0), 0.0f, std::sin(angle0));
			glm::vec3 edge1(std::cos(angle1), 0.0f, std::sin(angle1));

			triangles.insert(triangles.end(), { glm::vec3(0.0f), edge0, edge1 });
		}

		Mesh mesh;
		glm::vec3 insidePoint(0.0f, -1.0f, 0.0f);
		mesh.build(triangles, insidePoint);
		return mesh;
	}

	void buildGround(float centerX, float centerZ, std::function<float(float, float)> terrainHeight) {
		const int quadsPerSide = 120;
		const int vertsPerSide = quadsPerSide + 1;
		const float spacing = 2.0f;

		std::vector<glm::vec3> grid(vertsPerSide * vertsPerSide);
		for (int ix = 0; ix < vertsPerSide; ++ix) {
			float x = centerX + (ix - quadsPerSide / 2) * spacing;
			for (int iz = 0; iz < vertsPerSide; ++iz) {
				float z = centerZ + (iz - quadsPerSide / 2) * spacing;
				grid[ix * vertsPerSide + iz] = glm::vec3(x, terrainHeight(x, z), z);
			}
		}

		std::vector<glm::vec3> triangles;
		triangles.reserve(quadsPerSide * quadsPerSide * 6);
		for (int ix = 0; ix < quadsPerSide; ++ix) {
			for (int iz = 0; iz < quadsPerSide; ++iz) {
				glm::vec3 v00 = grid[ix * vertsPerSide + iz];
				glm::vec3 v10 = grid[(ix + 1) * vertsPerSide + iz];
				glm::vec3 v11 = grid[(ix + 1) * vertsPerSide + iz + 1];
				glm::vec3 v01 = grid[ix * vertsPerSide + iz + 1];
				addQuad(triangles, v00, v10, v11, v01);
			}
		}

		build(triangles, glm::vec3(centerX, -1000.0f, centerZ));
	}
};

#endif
