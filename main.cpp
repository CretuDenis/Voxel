#include <iostream>
#include <glad/glad.h>
#include <glfw3.h>
#include "Shader.h"
#include "VBO.h"
#include "VAO.h"
#include "EBO.h"
#include "Texture.h"
#include "Camera.h"
#include "Chunk.h"
#include "Rect.h"
#include "Block.h"
#include "ChunkRenderer.h"
#include "ChunkGenerator.h"
#include "FastNoiseLite.h"
#include "World.h"
#include <thread>
#include <unordered_map>
#include <mutex>
#include "Window.hpp"
#include <chrono>
#include "ChunkColumn.h"
#include <queue>


constexpr int renderDistance = 10;
constexpr int worldHeight = 20;

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	// make sure the viewport matches the new window dimensions; note that width and 
	// height will be significantly larger than specified on retina displays.
	glViewport(0, 0, width, height);
}

Chunk* getChunks(int x, int y, int z, int width, int height, int depth, Chunk* loadedChunks[WIDTH][HEIGHT][DEPTH])
{
	if (x < 0 || y < 0 || z < 0 || x >= width || y >= height || z >= depth)
		return nullptr;
	return loadedChunks[x][y][z];
}

int main()
{
	Window wind(1660, 1000, "Test");
	wind.setCursorPosCallBack(Camera::cameraMouseCallBack);

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		std::cout << "Failed to initialize GLAD" << std::endl;
		return -1;
	}
	glViewport(0, 0, 1660, 1000);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	glFrontFace(GL_CW);

	Shader shader("vertexShader.shader", "fragmentShader.shader");
	Shader testShader("testVertexShader.shader", "fragmentShader.shader");

	Texture minecraftCube("resources/test_atlas.png");
	shader.setUniform1i("ourTexture", 0);
	testShader.setUniform1f("numTextures", 8.0);

	glm::mat4 model(1.0f);
	glm::mat4 view(1.0f);
	view = glm::translate(view, glm::vec3(0.0f, 100.0f, -3.0f));
	glm::mat4 projection = glm::perspective(glm::radians(90.0f), 1.66f, 0.1f, 10000.0f);


	shader.setUniformMat4f("model", model);
	shader.setUniformMat4f("view", view);
	shader.setUniformMat4f("proj", projection);

	testShader.setUniformMat4f("model", model);
	testShader.setUniformMat4f("view", view);
	testShader.setUniformMat4f("proj", projection);

	float deltaTime = 0.0f;
	float lastFrame = 0.0f;

	FastNoiseLite noise;
	noise.SetSeed(time(0));
	noise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2S);
	noise.SetFractalType(FastNoiseLite::FractalType_FBm);
	noise.SetFractalOctaves(20);
	noise.SetFrequency(0.005);
	
	glm::vec3 playerPos = glm::vec3(100, 400, 100);
	glm::ivec3 playerChunks;

	playerChunks.x = static_cast<int>(playerPos.x) / chunk_width;
	playerChunks.z = static_cast<int>(playerPos.z) / chunk_height;

	std::queue<glm::ivec2> generating_queue;

	for (int x = playerChunks.x - renderDistance; x <= playerChunks.x + renderDistance; x++)
		for (int z = playerChunks.z - renderDistance; z <= playerChunks.z + renderDistance; z++)
			generating_queue.push(glm::ivec2(x, z));

	Camera::initCamera(playerPos);

	int num_of_faces = 1;
	int holdTime1 = 0;
	int holdTime2 = 0;

	int initY = 0;
	int initZ = 0; 

	loaded_chunks loaded_chunks;

	uint8_t chunk_block_buffer[chunk_width * chunk_depth * column_height]{};

	while (!wind.shouldClose())
	{
		float initFrame = glfwGetTime();

		float currentFrame = static_cast<float>(glfwGetTime());
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;

		Camera::processCameraInput(wind, deltaTime, num_of_faces, holdTime1, holdTime2);

		glClearColor(0.52, 0.68, 1.0, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glActiveTexture(GL_TEXTURE0);
		minecraftCube.bind();
		testShader.bind();
		view = Camera::getCameraView();
		testShader.setUniformMat4f("view", view);
		
		glm::vec3 playerPos = Camera::getCameraPos();
		if (static_cast<int>(playerPos.x) / chunk_width < playerChunks.x)
		{
			playerChunks.x = static_cast<int>(playerPos.x) / chunk_width;
			for (int z = playerChunks.z - renderDistance; z <= playerChunks.z + renderDistance; z++)
			{
				generating_queue.push(glm::ivec2(playerChunks.x - renderDistance,z));
			}
		}
		else if (static_cast<int>(playerPos.x) / chunk_width > playerChunks.x)
		{
			playerChunks.x = static_cast<int>(playerPos.x) / chunk_width;
			for (int z = playerChunks.z - renderDistance; z <= playerChunks.z + renderDistance; z++)
			{
				generating_queue.push(glm::ivec2(playerChunks.x + renderDistance, z));
			}
		}

		if (static_cast<int>(playerPos.z) / chunk_depth < playerChunks.z)
		{
			playerChunks.z = static_cast<int>(playerPos.z) / chunk_depth;
			for (int x = playerChunks.x - renderDistance; x <= playerChunks.x + renderDistance; x++)
			{
				generating_queue.push(glm::ivec2(x,playerChunks.z - renderDistance));
			}
		}
		else if (static_cast<int>(playerPos.z) / chunk_depth > playerChunks.z)
		{
			playerChunks.z = static_cast<int>(playerPos.z) / chunk_depth;
			for (int x = playerChunks.x - renderDistance; x <= playerChunks.x + renderDistance; x++)
			{
				generating_queue.push(glm::ivec2(x,playerChunks.z + renderDistance));
			}
		}

		if (!generating_queue.empty())
		{
			glm::ivec2 top = generating_queue.front();
			loaded_chunks.positions.push_back(top);
			generate_chunk_column(top, chunk_block_buffer, noise);
			uint32_t rendered_faces = generate_chunk_mesh(top, chunk_block_buffer, loaded_chunks.vaos, noise);
			loaded_chunks.rendered_faces.push_back(rendered_faces);
			memset(chunk_block_buffer, block_type::AIR_BLOCK, chunk_width * chunk_depth * column_height);
			generating_queue.pop();
		}

		for (int i = 0; i < loaded_chunks.vaos.size(); i++)
		{
			draw_chunk_mesh(testShader, loaded_chunks.vaos[i],glm::vec3(loaded_chunks.positions[i].x*chunk_width,0, loaded_chunks.positions[i].y * chunk_depth), loaded_chunks.rendered_faces[i]);
		}

		wind.swapBuffers();
		glfwPollEvents();
	}

	glfwTerminate();
	return 0;
}