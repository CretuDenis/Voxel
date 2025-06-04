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
#include <future>

constexpr int renderDistance = 20;
constexpr int worldHeight = 20;

// bug when trying to get the blocks in adjecent chunks
// current implementation doesn't support leafs, can generate the whole thing but it's wastefull
// maybe create a function that says generate sub column (x,z) -> the column? 

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	// make sure the viewport matches the new window dimensions; note that width and 
	// height will be significantly larger than specified on retina displays.
	glViewport(0, 0, width, height);
}
void gladInit()
{
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		std::cout << "Failed to initialize GLAD" << std::endl;
		return;
	}
	glViewport(0, 0, 1660, 1000);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	glFrontFace(GL_CW);
}
template <>
struct std::hash<glm::ivec2>
{
	std::size_t operator()(const glm::ivec2& k) const
	{
		using std::size_t;
		using std::hash;
		using std::string;

		return static_cast<uint64_t>(k.x) << 32 | k.y;
	}
};

static void generate_chunk_proc(uint8_t* chunk_block_buffer,const glm::ivec2 pos, FastNoiseLite noise, std::vector<uint32_t>& output_buffer)
{
	generate_chunk_column(pos, chunk_block_buffer, noise);
	//generate_chunk_column_bilerp(pos, chunk_block_buffer, noise);
	generate_chunk_mesh(pos, chunk_block_buffer, output_buffer, noise);

}

static void generate_chunk_proc_threaded(uint8_t* chunk_block_buffer, const glm::ivec2& pos, FastNoiseLite& noise, std::vector<uint32_t>& output_buffer)
{
	using namespace std::chrono;
	generate_chunk_column(pos, chunk_block_buffer, noise);
	generate_chunk_mesh_threaded(pos,chunk_block_buffer,std::ref(output_buffer), std::ref(noise), 2);

}

//

int main()
{
	Window wind(1660, 1000, "Test");
	wind.setCursorPosCallBack(Camera::cameraMouseCallBack);
	gladInit();

	Shader shader("vertexShader.shader", "fragmentShader.shader");
	Shader testShader("testVertexShader.shader", "fragmentShader.shader");

	Texture minecraftCube("resources/terrain.png");
	shader.setUniform1i("ourTexture", 0);
	testShader.setUniform1f("numTextures", 16.0);
	testShader.setUniform1f("numTextures", 16.0);

	using namespace std::chrono;

	glm::mat4 model(1.0f);
	glm::mat4 view(1.0f);
	view = glm::translate(view, glm::vec3(0.0f, 100.0f, -3.0f));
	glm::mat4 projection = glm::perspective(glm::radians(90.0f), 1.66f, 0.1f, 10000.0f);
	glm::mat4 water_offset(1.0f);
	water_offset = glm::translate(water_offset, glm::vec3(0.0f, -0.4f, 0.0f));

	shader.setUniformMat4f("model", model);
	shader.setUniformMat4f("view", view);
	shader.setUniformMat4f("proj", projection);
	
	testShader.setUniformMat4f("model", model);
	testShader.setUniformMat4f("view", view);
	testShader.setUniformMat4f("proj", projection);
	testShader.setUniformMat4f("water_offset", water_offset);

	float deltaTime = 0.0f;
	float lastFrame = 0.0f;
	float time = 0.0f;

	FastNoiseLite noise;
	{
		noise.SetSeed(1);
		noise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2S);
		noise.SetFractalType(FastNoiseLite::FractalType_FBm);
		noise.SetFractalOctaves(20);
		noise.SetFrequency(0.005);
	}

	glm::vec3 playerPos = glm::vec3(-4, 310, 0);
	Camera::initCamera(playerPos);
	glm::ivec3 playerChunks;

	playerChunks.x = static_cast<int>(playerPos.x) / chunk_width;
	playerChunks.z = static_cast<int>(playerPos.z) / chunk_height;

	std::queue<glm::ivec2> generating_queue;

	loaded_chunks loaded_chunks;
	loaded_chunks.positions.reserve(3000);
	loaded_chunks.rendered_faces.reserve(3000);
	loaded_chunks.vaoIds.reserve(3000);

	uint32_t max_threads = 8;
	std::unordered_map<glm::ivec2, bool> loaded_chunks_map;

	std::vector<std::thread> threads;

	threads.reserve(max_threads);
	for (int i = 0; i < max_threads; i++)
		threads.push_back(std::thread());

	generating_queue.push(glm::ivec2(playerChunks.x, playerChunks.z));
	int chunkRingWidth = 3;
	glm::ivec2 ringStart = glm::ivec2(playerChunks.x - 1, playerChunks.z - 1);
	while (chunkRingWidth <= 2*renderDistance+1)
	{
		for (int x = ringStart.x; x < ringStart.x + chunkRingWidth; x++)
			generating_queue.push(glm::ivec2(x, ringStart.y));
		for (int x = ringStart.x; x < ringStart.x + chunkRingWidth; x++)
			generating_queue.push(glm::ivec2(x, ringStart.y + chunkRingWidth-1));
		
		for(int z = ringStart.y+1; z < ringStart.y + chunkRingWidth - 1; z++)
			generating_queue.push(glm::ivec2(ringStart.x + chunkRingWidth - 1, z));
		for (int z = ringStart.y + 1; z < ringStart.y + chunkRingWidth - 1; z++)
			generating_queue.push(glm::ivec2(ringStart.x, z));

		chunkRingWidth += 2;
		ringStart.x -= 1;
		ringStart.y -= 1;
	}

	uint8_t** chunk_block_buffers = new uint8_t*[max_threads];
	for (int i = 0; i < max_threads; i++)
		chunk_block_buffers[i] = new uint8_t[total_blocks]{};

	std::vector<std::vector<uint32_t>> faces_buffers{};
	faces_buffers.reserve(max_threads);
	for (int i = 0; i < max_threads; i++)
		faces_buffers.emplace_back();

	for (int i = 0; i < max_threads; i++)
		faces_buffers[i].reserve(2000);

	while (!wind.shouldClose())
	{
		float initFrame = glfwGetTime();

		float currentFrame = static_cast<float>(glfwGetTime());
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;

		Camera::processCameraInput(wind, deltaTime);

		glClearColor(0.52, 0.68, 1.0, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glActiveTexture(GL_TEXTURE0);
		minecraftCube.bind();
		testShader.bind();
		view = Camera::getCameraView();
		testShader.setUniformMat4f("view", view);
		testShader.setUniform1f("u_time", time);
		time += 0.02;
		playerPos = Camera::getCameraPos();

		if (static_cast<int>(playerPos.x) / chunk_width < playerChunks.x)
		{
			playerChunks.x = static_cast<int>(playerPos.x) / chunk_width;
			for (int z = playerChunks.z - renderDistance; z <= playerChunks.z + renderDistance; z++)
			{
				auto findit = loaded_chunks_map.find(glm::ivec2(playerChunks.x - renderDistance, z));
				if (findit != loaded_chunks_map.end())
					continue;
				generating_queue.push(glm::ivec2(playerChunks.x - renderDistance, z));
				loaded_chunks_map[glm::ivec2(playerChunks.x - renderDistance, z)] = true;
			}
		}
		else if (static_cast<int>(playerPos.x) / chunk_width > playerChunks.x)
		{
			playerChunks.x = static_cast<int>(playerPos.x) / chunk_width;
			for (int z = playerChunks.z - renderDistance; z <= playerChunks.z + renderDistance; z++)
			{
				auto findit = loaded_chunks_map.find(glm::ivec2(playerChunks.x + renderDistance, z));
				if (findit != loaded_chunks_map.end())
					continue;
				generating_queue.push(glm::ivec2(playerChunks.x + renderDistance, z));
				loaded_chunks_map[glm::ivec2(playerChunks.x + renderDistance, z)] = true;
			}
		}

		if (static_cast<int>(playerPos.z) / chunk_depth < playerChunks.z)
		{
			playerChunks.z = static_cast<int>(playerPos.z) / chunk_depth;
			for (int x = playerChunks.x - renderDistance; x <= playerChunks.x + renderDistance; x++)
			{
				auto findit = loaded_chunks_map.find(glm::ivec2(x, playerChunks.z - renderDistance));
				if (findit != loaded_chunks_map.end())
					continue;
				generating_queue.push(glm::ivec2(x, playerChunks.z - renderDistance));
				loaded_chunks_map[glm::ivec2(x, playerChunks.z - renderDistance)] = true;
			}
		}
		else if (static_cast<int>(playerPos.z) / chunk_depth > playerChunks.z)
		{
			playerChunks.z = static_cast<int>(playerPos.z) / chunk_depth;
			for (int x = playerChunks.x - renderDistance; x <= playerChunks.x + renderDistance; x++)
			{
				auto findit = loaded_chunks_map.find(glm::ivec2(x, playerChunks.z + renderDistance));
				if (findit != loaded_chunks_map.end())
					continue;
				generating_queue.push(glm::ivec2(x,playerChunks.z + renderDistance));
				loaded_chunks_map[glm::ivec2(x, playerChunks.z + renderDistance)] = true;
			}
		}
		// single threaded for whatever reasson
			//uint32_t time_to_process = 0;
			//
			//if (!generating_queue.empty())
			//{
			//	glm::ivec2 top = generating_queue.front();
			//	loaded_chunks.positions.push_back(top);
			//
			//	auto begin = std::chrono::high_resolution_clock::now();
			//	generate_chunk_column(top, chunk_block_buffer, noise);
			//	faces_buffer.clear();
			//
			//	generate_chunk_mesh(top, chunk_block_buffer, faces_buffer, noise);
			//
			//	uint32_t rendered_faces = send_chunk_mesh(faces_buffer, loaded_chunks.vaoIds);
			//	loaded_chunks.rendered_faces.push_back(rendered_faces);
			//	memset(chunk_block_buffer, block_type::AIR_BLOCK, chunk_width * chunk_depth * column_height);
			//	generating_queue.pop();
			//
			//	auto end = std::chrono::high_resolution_clock::now();
			//	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - begin);
			//	time_to_process = duration.count();
			//}
		

		// to improve using a thread pool maybe
		if (!generating_queue.empty())
		{
			int num_threads = generating_queue.size() > max_threads ? max_threads : generating_queue.size();
			
			auto mainTop = generating_queue.front();
			generating_queue.pop();
			loaded_chunks.positions.emplace_back(mainTop);

			for (int i = 1; i < num_threads; i++)
			{
				auto top = generating_queue.front();
				generating_queue.pop();
				loaded_chunks.positions.emplace_back(top);
				assert(chunk_block_buffers[i] != nullptr);
				threads[i] = std::thread(generate_chunk_proc,chunk_block_buffers[i], top, noise, std::ref(faces_buffers[i]));
			}
			
			// main thread work

			//generate_chunk_column(mainTop, chunk_block_buffers[0], noise);
			generate_chunk_column_bilerp(mainTop, chunk_block_buffers[0], noise);
			generate_chunk_mesh(mainTop, chunk_block_buffers[0], faces_buffers[0], noise);

			//

			for (int i = 1; i < num_threads; i++)
				threads[i].join();
			for (int i = 0; i < num_threads; i++)
			{
				size_t generated_faces = send_chunk_mesh(faces_buffers[i], loaded_chunks.vaoIds);
				faces_buffers[i].clear();
				loaded_chunks.rendered_faces.push_back(generated_faces);
				memset(chunk_block_buffers[i], 0, total_blocks*sizeof(uint8_t));
			}

		}


		int32_t num_loaded_chunks = loaded_chunks.vaoIds.size();
		for (int i = 0; i < num_loaded_chunks; i++)
			draw_chunk_mesh(testShader, loaded_chunks.vaoIds[i],glm::vec3(loaded_chunks.positions[i].x*chunk_width,0, loaded_chunks.positions[i].y * chunk_depth), loaded_chunks.rendered_faces[i]);

		std::string title = "FPS: " + std::to_string(1.0f / deltaTime) + " LOADED CHUNKS: " + std::to_string(num_loaded_chunks);
		glfwSetWindowTitle(wind.getWindowPointer(), title.c_str());

		wind.swapBuffers();
		glfwPollEvents();
	}

	glfwTerminate();
	return 0;
}