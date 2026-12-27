#ifndef _PLAYER_H_
#define _PLAYER_H_

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "world.h"

const float MIN_SPEED = 2.0f;
const float MAX_SPEED = 12.0f;
const float ACCELERATION = 4.0f;

const float MAX_ROLL = 0.8f;
const float MAX_PITCH = 0.6f;
const float TURN_SPEED = 1.5f;
const float TILT_SPEED = 6.0f;

const float MIN_HEIGHT = 0.5f;
const float MAX_HEIGHT = 20.0f;

const float CAMERA_DISTANCE = 3.0f;
const float CAMERA_HEIGHT = 1.0f;

struct Player {
	glm::vec3 position{ 28.0f, 3.5f, 0.0f };
	float speed = 5.0f;
	float yaw = 0.0f;
	float pitch = 0.0f;
	float roll = 0.0f;

	void update(float deltaTime, float turn, float climb, float accelerate) {
		float tiltStep = TILT_SPEED * deltaTime;

		roll = glm::mix(roll, turn * MAX_ROLL, tiltStep);
		pitch = glm::mix(pitch, climb * MAX_PITCH, tiltStep);
		yaw -= roll * TURN_SPEED * deltaTime;

		speed = glm::clamp(speed + accelerate * ACCELERATION * deltaTime, MIN_SPEED, MAX_SPEED);
		position += forward() * speed * deltaTime;
		position.y = glm::clamp(position.y, terrainHeight(position.x, position.z) + MIN_HEIGHT, MAX_HEIGHT);
	}

	glm::mat4 modelMatrix() const {
		glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
		model = glm::rotate(model, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
		model = glm::rotate(model, pitch, glm::vec3(1.0f, 0.0f, 0.0f));
		model = glm::rotate(model, -roll, glm::vec3(0.0f, 0.0f, 1.0f));
		return model;
	}

	glm::vec3 forward() const {
		return glm::vec3(modelMatrix() * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f));
	}

	glm::vec3 cameraPosition() const {
		glm::vec3 camera = position - forward() * CAMERA_DISTANCE;
		camera.y = glm::max(camera.y + CAMERA_HEIGHT, terrainHeight(camera.x, camera.z) + MIN_HEIGHT);
		return camera;
	}
};

#endif
