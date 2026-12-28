#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <tiny_gltf.h>

#include <render/shader.h>

#include <vector>
#include <map>
#include <algorithm>
#include <cassert>
#include <iostream>
#include <iomanip>
#include <sstream>
#define _USE_MATH_DEFINES
#include <math.h>

#include "common.h"
#include "texture.h"
#include "mesh.h"
#include "world.h"
#include "player.h"
#include "framebuffer.h"
#include "scenegrid.h"

static GLFWwindow *window;
static int windowWidth = 1280;
static int windowHeight = 720;

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode);

// OpenGL camera view parameters
static glm::vec3 eye_center(-278.0f, 273.0f, 800.0f);
static glm::vec3 lookat(0, 1, 0);
static glm::vec3 up(0.0f, 1.0f, 0.0f);
static float FoV = 60.0f;
static float zNear = 0.1f;
static float zFar = 300.0f;

// Shadow mapping
static glm::vec3 lightUp(0, 0, 1);
static int shadowMapWidth = 2048;
static int shadowMapHeight = 2048;

static float depthSize = 50.f;
static float depthNear = 1.f;
static float depthFar = 200.f;

glm::vec3 moonDirection = glm::normalize(glm::vec3(0.55f, 0.5f, -0.55f));

// Animation
static bool playAnimation = true;
static float playbackSpeed = 1.0f;

#include "animatedmodel.h"
static float viewAzimuth = 0;
static float viewPolar = glm::radians(55.0f);
static float viewDistance = 45;
static bool orbitCamera = false;

static float bloomBlurSize = 8.0f;
static float occlusionBlurSize = 2.0f;

// Cells drawn around the center
static int viewRadius = 10;
static float viewCenterDistance = 64.0f;
static float skySize = 100.0f;

static float maxDeltaTime = 0.05f;
static int snowflakeCount = 3000;

static const int FLAP_ANIMATION = 0;
static const int GLIDE_ANIMATION = 1;
static float maxGlidePitch = -0.1f;

static int reindeerRadius = 6;
static float reindeerSpeed = 1.25f;
static float reindeerPondDistance = 0.9f;

static void updateEye() {
	eye_center.x = lookat.x + viewDistance * std::sin(viewPolar) * std::cos(viewAzimuth);
	eye_center.y = lookat.y + viewDistance * std::cos(viewPolar);
	eye_center.z = lookat.z - viewDistance * std::sin(viewPolar) * std::sin(viewAzimuth);
}

int main(void) {
	// Initialise GLFW
	if (!glfwInit()) {
		std::cerr << "Failed to initialize GLFW." << std::endl;
		return -1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // For MacOS
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	// Open a window and create its OpenGL context
	window = glfwCreateWindow(windowWidth, windowHeight, "Final Project", NULL, NULL);
	if (window == NULL) {
		std::cerr << "Failed to open a GLFW window." << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);

	// Ensure we can capture the escape key being pressed below
	glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);
	glfwSetKeyCallback(window, key_callback);

	// Load OpenGL functions, gladLoadGL returns the loaded version, 0 on error.
	int version = gladLoadGL(glfwGetProcAddress);
	if (version == 0) {
		std::cerr << "Failed to initialize OpenGL context." << std::endl;
		return -1;
	}

	GLuint framebufferID;
	glGenFramebuffers(1, &framebufferID);
	glBindFramebuffer(GL_FRAMEBUFFER, framebufferID);

	GLuint depthMapTexture;
	glGenTextures(1, &depthMapTexture);
	glBindTexture(GL_TEXTURE_2D, depthMapTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, shadowMapWidth, shadowMapHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMapTexture, 0);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	// Background
	glClearColor(0.2f, 0.2f, 0.25f, 0.0f);

	glEnable(GL_DEPTH_TEST);

	GLuint programID = LoadShadersFromFile(projectPath("shaders/scene.vert").c_str(), projectPath("shaders/scene.frag").c_str());
	glUseProgram(programID);
	auto uniform = [&](const char *name) { return glGetUniformLocation(programID, name); };
	GLint mvpID = uniform("MVP");
	GLint modelID = uniform("modelMatrix");
	GLint materialID = uniform("material");
	GLint positionID = uniform("objectPosition");
	GLint scaleID = uniform("objectScale");
	GLint lightMvpMatrixID = uniform("lightMVP");
	GLint cameraPositionID = uniform("cameraPosition");

	glUniform3fv(uniform("moonDirection"), 1, &moonDirection[0]);
	glUniform1i(uniform("depthMap"), 1);

	auto bindTexture = [&](int unit, GLuint texture, const char *sampler) {
		glActiveTexture(GL_TEXTURE0 + unit);
		glBindTexture(GL_TEXTURE_2D, texture);
		glActiveTexture(GL_TEXTURE0);

		glUniform1i(uniform(sampler), unit);
	};

	bindTexture(2, LoadTextureTileBox(projectPath("assets/textures/snow.jpg").c_str()), "snowTexture");
	bindTexture(3, LoadTextureTileBox(projectPath("assets/textures/village.jpg").c_str()), "villageTexture");

	makeTexture(9, GL_RGBA32F, GL_RGBA, GRID_WIDTH, GRID_SIZE, GL_NEAREST);
	glUniform1i(uniform("sceneGrid"), 9);

	GLuint snowID = LoadShadersFromFile(projectPath("shaders/snow.vert").c_str(), projectPath("shaders/snow.frag").c_str());
	glEnable(GL_PROGRAM_POINT_SIZE);

	GLuint sceneFBO = makeFramebuffer(makeTexture(4, GL_RGBA16F, GL_RGBA, windowWidth, windowHeight, GL_LINEAR));
	GLuint sceneDepth = makeTexture(5, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, windowWidth, windowHeight, GL_LINEAR);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, sceneDepth, 0);

	GLuint bloomFBO = makeFramebuffer(makeTexture(6, GL_RGBA16F, GL_RGBA, windowWidth / 2, windowHeight / 2, GL_LINEAR));
	GLuint blurFBO = makeFramebuffer(makeTexture(7, GL_RGBA16F, GL_RGBA, windowWidth / 2, windowHeight / 2, GL_LINEAR));
	GLuint occlusionFBO = makeFramebuffer(makeTexture(8, GL_R16F, GL_RED, windowWidth / 2, windowHeight / 2, GL_LINEAR));

	GLuint bloomID = LoadShadersFromFile(projectPath("shaders/fullscreen.vert").c_str(), projectPath("shaders/bloom.frag").c_str());
	glUseProgram(bloomID);
	glUniform1i(glGetUniformLocation(bloomID, "sceneTexture"), 4);

	GLuint blurID = LoadShadersFromFile(projectPath("shaders/fullscreen.vert").c_str(), projectPath("shaders/blur.frag").c_str());

	GLuint occlusionID = LoadShadersFromFile(projectPath("shaders/fullscreen.vert").c_str(), projectPath("shaders/ambientocclusion.frag").c_str());
	glUseProgram(occlusionID);
	glUniform1i(glGetUniformLocation(occlusionID, "depthTexture"), 5);

	GLuint postprocessID = LoadShadersFromFile(projectPath("shaders/fullscreen.vert").c_str(), projectPath("shaders/postprocess.frag").c_str());
	glUseProgram(postprocessID);
	glUniform1i(glGetUniformLocation(postprocessID, "sceneTexture"), 4);
	glUniform1i(glGetUniformLocation(postprocessID, "bloomTexture"), 6);
	glUniform1i(glGetUniformLocation(postprocessID, "occlusionTexture"), 8);

	auto blur = [&](GLuint framebuffer, int textureUnit, float blurSize) {
		glUseProgram(blurID);
		glUniform1f(glGetUniformLocation(blurID, "blurSize"), blurSize);

		glUniform1i(glGetUniformLocation(blurID, "image"), textureUnit);
		glUniform2f(glGetUniformLocation(blurID, "direction"), 1.0f, 0.0f);
		drawFullscreen(blurFBO, windowWidth / 2, windowHeight / 2);

		glUniform1i(glGetUniformLocation(blurID, "image"), 7);
		glUniform2f(glGetUniformLocation(blurID, "direction"), 0.0f, 1.0f);
		drawFullscreen(framebuffer, windowWidth / 2, windowHeight / 2);
	};

	box = Mesh::box();
	roof = Mesh::roof();
	tree = Mesh::tree();
	disc = Mesh::disc();

	Rng snowRng(0, 0);
	std::vector<glm::vec3> snowPositions;
	for (int i = 0; i < snowflakeCount; ++i) {
		snowPositions.push_back(glm::vec3(snowRng.range(0.0f, 1.0f), snowRng.range(0.0f, 1.0f), snowRng.range(0.0f, 1.0f)));
	}

	Mesh snowflakes;
	snowflakes.build(snowPositions, glm::vec3(0.0f));

	Mesh ground;
	glm::vec2 groundCenter(INFINITY);

	auto drawMesh = [&](const Mesh &mesh, glm::mat4 model, glm::mat4 vp, int material, glm::vec3 position, glm::vec3 scale) {
		glm::mat4 mvp = vp * model;
		glUniformMatrix4fv(mvpID, 1, GL_FALSE, &mvp[0][0]);
		glUniformMatrix4fv(modelID, 1, GL_FALSE, &model[0][0]);
		glUniform1i(materialID, material);
		glUniform3fv(positionID, 1, &position[0]);
		glUniform3fv(scaleID, 1, &scale[0]);
		mesh.draw();
	};

	auto drawObject = [&](const Object &object, glm::mat4 vp) {
		glm::mat4 model = glm::translate(glm::mat4(1.0f), object.position);
		model = glm::scale(model, object.scale);
		if (object.rotated) {
			model = glm::rotate(model, glm::half_pi<float>(), glm::vec3(0.0f, 1.0f, 0.0f));
		}
		drawMesh(*object.mesh, model, vp, object.material, object.position, object.scale);
	};

	auto forEachObject = [&](glm::vec3 around, int radius, auto action) {
		forEachCell(around.x, around.z, radius, [&](int cellX, int cellZ, const Cell &cell) {
			for (int i = 0; i < cell.count; ++i) {
				action(cell.objects[i]);
			}
		});
	};

	auto drawCells = [&](glm::mat4 vp, glm::vec3 around, int radius) {
		forEachObject(around, radius, [&](const Object &object) { drawObject(object, vp); });
	};

	AnimatedModel owl;
	owl.initialize("assets/models/owl/owl.gltf", "assets/models/owl/owl.jpg");

	AnimatedModel reindeer;
	reindeer.initialize("assets/models/reindeer/reindeer.gltf", "assets/models/reindeer/reindeer.jpg");

	Player player;
	auto isKeyDown = [](int key) { return glfwGetKey(window, key) == GLFW_PRESS ? 1.0f : 0.0f; };

	// Camera setup
	glm::mat4 viewMatrix, projectionMatrix;
	projectionMatrix = glm::perspective(glm::radians(FoV), (float)windowWidth / windowHeight, zNear, zFar);
	glm::mat4 inverseProjection = glm::inverse(projectionMatrix);

	glUseProgram(occlusionID);
	glUniformMatrix4fv(glGetUniformLocation(occlusionID, "projection"), 1, GL_FALSE, &projectionMatrix[0][0]);
	glUniformMatrix4fv(glGetUniformLocation(occlusionID, "inverseProjection"), 1, GL_FALSE, &inverseProjection[0][0]);

	// Time and frame rate tracking
	static double lastTime = glfwGetTime();
	float time = 0.0f;	// Animation time
	float fTime = 0.0f; // Time for measuring fps
	unsigned long frames = 0;

	do {
		// Update states for animation
		double currentTime = glfwGetTime();
		float deltaTime = float(currentTime - lastTime);
		lastTime = currentTime;

		if (playAnimation) {
			time += deltaTime * playbackSpeed;
		}

		if (playAnimation && !orbitCamera) {
			float turn = isKeyDown(GLFW_KEY_RIGHT) - isKeyDown(GLFW_KEY_LEFT);
			float climb = isKeyDown(GLFW_KEY_UP) - isKeyDown(GLFW_KEY_DOWN);
			float accelerate = isKeyDown(GLFW_KEY_W) - isKeyDown(GLFW_KEY_S);
			player.update(std::min(deltaTime, maxDeltaTime), turn, climb, accelerate);
		}
		owl.update(time, player.pitch < maxGlidePitch ? GLIDE_ANIMATION : FLAP_ANIMATION);
		reindeer.update(time, 0);

		lookat = player.position + player.forward();
		updateEye();
		glm::vec3 eye = orbitCamera ? eye_center : player.cameraPosition();
		glm::vec3 target = lookat;
		glm::mat4 vp = projectionMatrix * glm::lookAt(eye, target, up);

		glm::vec3 lightTarget = glm::floor(player.position / CELL_SIZE) * CELL_SIZE;
		glm::mat4 lightViewMatrix = glm::lookAt(lightTarget + moonDirection * 100.0f, lightTarget, lightUp);
		glm::mat4 lightProjectionMatrix = glm::ortho(-depthSize, depthSize, -depthSize, depthSize, depthNear, depthFar);
		glm::mat4 lightMVP = lightProjectionMatrix * lightViewMatrix;

		auto drawReindeer = [&](glm::mat4 vp) {
			forEachObject(player.position, reindeerRadius, [&](const Object &object) {
				if (object.material == ICE) {
					float walkRadius = object.scale.x + reindeerPondDistance;
					float angle = time * reindeerSpeed / walkRadius;

					glm::mat4 model = glm::translate(glm::mat4(1.0f), object.position);
					model = glm::rotate(model, -angle, glm::vec3(0.0f, 1.0f, 0.0f));
					model = glm::translate(model, glm::vec3(walkRadius, 0.0f, 0.0f));
					reindeer.render(vp, lightMVP, model);
				}
			});
		};

		glBindFramebuffer(GL_FRAMEBUFFER, framebufferID);
		glViewport(0, 0, shadowMapWidth, shadowMapHeight);
		glClear(GL_DEPTH_BUFFER_BIT);
		glUseProgram(programID);
		owl.render(lightMVP, lightMVP, player.modelMatrix());
		drawReindeer(lightMVP);
		glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO);
		glViewport(0, 0, windowWidth, windowHeight);

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, depthMapTexture);
		glActiveTexture(GL_TEXTURE0);

		glUseProgram(programID);
		glUniformMatrix4fv(lightMvpMatrixID, 1, GL_FALSE, &lightMVP[0][0]);
		glUniform3fv(cameraPositionID, 1, &eye[0]);

		glDepthMask(GL_FALSE);
		drawObject({ &box, SKY, eye, glm::vec3(skySize) }, vp);
		glDepthMask(GL_TRUE);

		glm::vec3 viewCenter = eye + glm::normalize(target - eye) * viewCenterDistance;
		glm::vec2 nearestBlock = glm::round(glm::vec2(viewCenter.x, viewCenter.z) / BLOCK_SIZE) * BLOCK_SIZE;

		if (groundCenter != nearestBlock) {
			groundCenter = nearestBlock;
			ground.buildGround(groundCenter.x, groundCenter.y, terrainHeight);
			updateSceneGrid(9, groundCenter);
		}

		drawMesh(ground, glm::mat4(1.0f), vp, SNOW, glm::vec3(0.0f), glm::vec3(1.0f));
		drawCells(vp, viewCenter, viewRadius);
		owl.render(vp, lightMVP, player.modelMatrix());
		drawReindeer(vp);

		glUseProgram(snowID);
		glUniformMatrix4fv(glGetUniformLocation(snowID, "VP"), 1, GL_FALSE, &vp[0][0]);
		glUniform3fv(glGetUniformLocation(snowID, "cameraPosition"), 1, &eye[0]);
		glUniform1f(glGetUniformLocation(snowID, "time"), time);

		glDepthMask(GL_FALSE);
		glBindVertexArray(snowflakes.vao);
		glDrawArrays(GL_POINTS, 0, snowflakeCount);
		glDepthMask(GL_TRUE);

		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, 0);
		glActiveTexture(GL_TEXTURE0);

		glDisable(GL_DEPTH_TEST);
		glUseProgram(bloomID);
		drawFullscreen(bloomFBO, windowWidth / 2, windowHeight / 2);
		blur(bloomFBO, 6, bloomBlurSize);

		glUseProgram(occlusionID);
		drawFullscreen(occlusionFBO, windowWidth / 2, windowHeight / 2);
		blur(occlusionFBO, 8, occlusionBlurSize);

		glUseProgram(postprocessID);
		drawFullscreen(0, windowWidth, windowHeight);
		glEnable(GL_DEPTH_TEST);

		// FPS tracking
		// Count number of frames over a few seconds and take average
		frames++;
		fTime += deltaTime;
		if (fTime > 2.0f) {
			float fps = frames / fTime;
			frames = 0;
			fTime = 0;

			std::stringstream stream;
			stream << std::fixed << std::setprecision(2) << "Final Project | Frames per second (FPS): " << fps;
			glfwSetWindowTitle(window, stream.str().c_str());
		}

		// Swap buffers
		glfwSwapBuffers(window);
		glfwPollEvents();

	} // Check if the ESC key was pressed or the window was closed
	while (!glfwWindowShouldClose(window));

	// Clean up

	// Close OpenGL window and terminate GLFW
	glfwTerminate();

	return 0;
}

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode) {
	if (key == GLFW_KEY_R && action == GLFW_PRESS) {
		eye_center = glm::vec3(-278.0f, 273.0f, 800.0f);
	}

	if (key == GLFW_KEY_UP && (action == GLFW_REPEAT || action == GLFW_PRESS)) {
		viewPolar -= 0.1f;
		viewPolar = std::clamp(viewPolar, 0.05f, (float)M_PI / 2);
	}

	if (key == GLFW_KEY_DOWN && (action == GLFW_REPEAT || action == GLFW_PRESS)) {
		viewPolar += 0.1f;
		viewPolar = std::clamp(viewPolar, 0.05f, (float)M_PI / 2);
	}

	if (key == GLFW_KEY_LEFT && (action == GLFW_REPEAT || action == GLFW_PRESS)) {
		viewAzimuth -= 0.1f;
	}

	if (key == GLFW_KEY_RIGHT && (action == GLFW_REPEAT || action == GLFW_PRESS)) {
		viewAzimuth += 0.1f;
	}

	if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) {
		playAnimation = !playAnimation;
	}

	if (key == GLFW_KEY_F && action == GLFW_PRESS) {
		orbitCamera = !orbitCamera;
	}

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);
}