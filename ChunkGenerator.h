#pragma once
#include "Chunk.h"
#include "FastNoiseLite.h"
#include "glm/vec2.hpp"
#include "World.h"
#include <thread>
#include <unordered_map>

#define LEFT 0
#define RIGHT 1
#define UP 2
#define DOWN 3
#define FRONT 4
#define BACK 5

class ChunkGenerator
{
public:
	static int generateChunk(Chunk* fov[WIDTH][HEIGHT][DEPTH], const glm::vec3& inFovOffset, const glm::vec3& chunkOffset, FastNoiseLite& noise, const glm::vec3& playerPos = glm::vec3(0))
	{
		int playerHeight = 0;

		float beginX = chunkOffset.x * 16.0f;
		float endX = (chunkOffset.x + 1) * 16.0f;
		float beginZ = chunkOffset.z * 16.0f;
		float endZ = (chunkOffset.z + 1) * 16.0f;
		float increment = 1.0;
		if (chunkOffset.x < 0)
		{
			beginX = chunkOffset.x * 16 + 1;
			endX = (chunkOffset.x + 1) * 16 + 1;
		}
		if (chunkOffset.z < 0)
		{
			beginZ = chunkOffset.z * 16 + 1;
			endZ = (chunkOffset.z + 1) * 16 + 1;
		}
		for (float noiseX = beginX; noiseX < endX; noiseX += increment)
		{
			for (float noiseZ = beginZ; noiseZ < endZ; noiseZ += increment)
			{
				float noiseValue = (1.0f - noise.GetNoise(noiseX / 5.0f, noiseZ / 5.0f)) * (1.0f - noise.GetNoise(noiseX / 5.0f, noiseZ / 5.0f));
				int height = noiseValue * MAX_HEIGHT / 2;
				while (height > -1)
				{
					int chunkXIndex = (int)inFovOffset.x;
					int chunkYIndex = height / 16;
					int chunkZIndex = (int)inFovOffset.z;

					int inChunkX = (int)noiseX % 16;
					unsigned int inChunkY = height % 16;
					int inChunkZ = (int)noiseZ % 16;
					if (chunkOffset.x < 0)
						inChunkX = (int)(noiseX - beginX);
				
					fov[chunkXIndex][chunkYIndex][chunkZIndex]->setBlock(glm::vec3(inChunkX, inChunkY, inChunkZ), DIRT);
					height--;
				}
			}
		}
		return playerHeight;
	}

	static Chunk* generateChunk(const glm::vec3& chunkOffset, FastNoiseLite& noise)
	{
		Chunk* result = new Chunk(chunkOffset);
		int chunkY = (int)chunkOffset.y;
		float beginX = chunkOffset.x * 16.0f;
		float endX = (chunkOffset.x + 1) * 16.0f;
		float beginZ = chunkOffset.z * 16.0f;
		float endZ = (chunkOffset.z + 1) * 16.0f;
		if (chunkOffset.x < 0)
		{
			beginX = chunkOffset.x * 16 + 1;
			endX = (chunkOffset.x + 1) * 16 + 1;
		}
		if (chunkOffset.z < 0)
		{
			beginZ = chunkOffset.z * 16 + 1;
			endZ = (chunkOffset.z + 1) * 16 + 1;
		}
		for (float noiseX = beginX; noiseX < endX; noiseX += 1.0f)
		{
			for (float noiseZ = beginZ; noiseZ < endZ; noiseZ += 1.0f)
			{
				float noiseValue = (1.0f - noise.GetNoise(noiseX / 5.0f, noiseZ / 5.0f)) * (1.0f - noise.GetNoise(noiseX / 5.0f, noiseZ / 5.0f));
				int noiseHeight = noiseValue * MAX_HEIGHT / 2;
				int correspondingChunk = noiseHeight / 16;

				int inChunkX = (int)noiseX % 16;
				int inChunkZ = (int)noiseZ % 16;
				if (chunkOffset.x < 0)
					inChunkX = (int)(noiseX - beginX);
				if (chunkOffset.z < 0)
					inChunkZ = (int)(noiseZ - beginZ);
				if (correspondingChunk < chunkY)
				{
					for (int y = 0; y < 16; y++)
						result->setBlock(glm::vec3(inChunkX,y,inChunkZ),AIR); 
				}
				else if (correspondingChunk > chunkY)
				{
					for (int y = 0; y < 16; y++)
						result->setBlock(glm::vec3(inChunkX, y, inChunkZ), DIRT);
				}
				else
				{
					for (int y = 0; y <= noiseHeight%16; y++)
						result->setBlock(glm::vec3(inChunkX, y, inChunkZ), DIRT);
				}
			}
		}

		return result;
	}
	
	static void threadGenProc(Chunk* chunk, const glm::vec2 inChunkPos, FastNoiseLite& noise)
	{
		glm::vec3 chunkOffset = chunk->getChunkPos();
		int chunkY = (int)chunkOffset.y;
		float beginX = chunkOffset.x < 0 ? chunkOffset.x * 16 + 1 : chunkOffset.x * 16.0f;
		float beginZ = chunkOffset.z < 0 ? chunkOffset.z * 16 + 1 : chunkOffset.z * 16.0f;
		float noiseX = beginX + inChunkPos.x;
		float noiseZ = beginZ + inChunkPos.y;
		float noiseValue = (1.0f - noise.GetNoise(noiseX / 5.0f, noiseZ / 5.0f)) * (1.0f - noise.GetNoise(noiseX / 5.0f, noiseZ / 5.0f));
		int noiseHeight = noiseValue * MAX_HEIGHT / 2;
		int correspondingChunk = noiseHeight / 16;
		if (correspondingChunk < chunkY)
		{
			for (int y = 0; y < 16; y++)
				chunk->setBlock(glm::vec3(inChunkPos.x, y, inChunkPos.y), AIR);
		}
		else if (correspondingChunk > chunkY)
		{
			for (int y = 0; y < 16; y++)
				chunk->setBlock(glm::vec3(inChunkPos.x, y, inChunkPos.y), DIRT);
		}
		else
		{
			for (int y = 0; y <= noiseHeight % 16; y++)
				chunk->setBlock(glm::vec3(inChunkPos.x, y, inChunkPos.y), DIRT);
		}
	}

	static Chunk* ThreadedGenerateChunk(const glm::vec3& chunkOffset, FastNoiseLite& noise)
	{
		Chunk* result = new Chunk(chunkOffset);
		int chunkY = (int)chunkOffset.y;
		float beginX = chunkOffset.x * 16.0f;
		float endX = (chunkOffset.x + 1) * 16.0f;
		float beginZ = chunkOffset.z * 16.0f;
		float endZ = (chunkOffset.z + 1) * 16.0f;
		float increment = 1.0;
		if (chunkOffset.x < 0)
		{
			beginX = chunkOffset.x * 16 + 1;
			endX = (chunkOffset.x + 1) * 16 + 1;
		}
		if (chunkOffset.z < 0)
		{
			beginZ = chunkOffset.z * 16 + 1;
			endZ = (chunkOffset.z + 1) * 16 + 1;
		}
		std::thread threads[16][16];
		for (int x = 0; x < 16; x++)
			for (int z = 0; z < 16; z++)
				threads[x][z] = std::thread(threadGenProc, result, glm::vec2(x, z), std::ref(noise));
		
		for (int x = 0; x < 16; x++)
			for (int z = 0; z < 16; z++)
				threads[x][z].join();
		return result;
	}

	static void generateChunk(Chunk** generatedChunk,const glm::vec3& chunkOffset, FastNoiseLite& noise)
	{
		if (*generatedChunk == nullptr)
			*generatedChunk = new Chunk(chunkOffset);
		int chunkY = (int)chunkOffset.y;
		float beginX = chunkOffset.x * 16.0f;
		float endX = (chunkOffset.x + 1) * 16.0f;
		float beginZ = chunkOffset.z * 16.0f;
		float endZ = (chunkOffset.z + 1) * 16.0f;
		float increment = 1.0;
		if (chunkOffset.x < 0)
		{
			beginX = chunkOffset.x * 16 + 1;
			endX = (chunkOffset.x + 1) * 16 + 1;
		}
		if (chunkOffset.z < 0)
		{
			beginZ = chunkOffset.z * 16 + 1;
			endZ = (chunkOffset.z + 1) * 16 + 1;
		}
		for (float noiseX = beginX; noiseX < endX; noiseX += 1.0f)
		{
			for (float noiseZ = beginZ; noiseZ < endZ; noiseZ += 1.0f)
			{
				float noiseValue = (1.0f - noise.GetNoise(noiseX / 5.0f, noiseZ / 5.0f)) * (1.0f - noise.GetNoise(noiseX / 5.0f, noiseZ / 5.0f));
				int noiseHeight = noiseValue * MAX_HEIGHT / 2;
				int correspondingChunk = noiseHeight / 16;

				int inChunkX = (int)noiseX % 16;
				int inChunkZ = (int)noiseZ % 16;
				if (chunkOffset.x < 0)
					inChunkX = (int)(noiseX - beginX);
				if (chunkOffset.z < 0)
					inChunkZ = (int)(noiseZ - beginZ);
				if (correspondingChunk < chunkY)
				{
					for (int y = 0; y <= 15; y++)
						(*generatedChunk)->setBlock(glm::vec3(inChunkX, y, inChunkZ), AIR);
				}
				else if (correspondingChunk > chunkY)
				{
					for (int y = 0; y <= 15; y++)
						(*generatedChunk)->setBlock(glm::vec3(inChunkX, y, inChunkZ), DIRT);
				}
				else
				{
					for (int y = 0; y <= noiseHeight % 16; y++)
						(*generatedChunk)->setBlock(glm::vec3(inChunkX, y, inChunkZ), DIRT);
				}
			}
		}
	}

	static int generateChunk(std::unordered_map<glm::vec3,Chunk*> loadedChunks, const glm::vec3& inFovOffset, const glm::vec3& chunkOffset, FastNoiseLite& noise, const glm::vec3& playerPos = glm::vec3(0))
	{
		int playerHeight = 0;

		float beginX = chunkOffset.x * 16.0f;
		float endX = (chunkOffset.x + 1) * 16.0f;
		float beginZ = chunkOffset.z * 16.0f;
		float endZ = (chunkOffset.z + 1) * 16.0f;
		float increment = 1.0;
		if (chunkOffset.x < 0)
		{
			beginX = chunkOffset.x * 16 + 1;
			endX = (chunkOffset.x + 1) * 16 + 1;
		}
		if (chunkOffset.z < 0)
		{
			beginZ = chunkOffset.z * 16 + 1;
			endZ = (chunkOffset.z + 1) * 16 + 1;
		}
		for (float noiseX = beginX; noiseX < endX; noiseX += increment)
		{
			for (float noiseZ = beginZ; noiseZ < endZ; noiseZ += increment)
			{
				float noiseValue = (1.0f - noise.GetNoise(noiseX / 5.0f, noiseZ / 5.0f)) * (1.0f - noise.GetNoise(noiseX / 5.0f, noiseZ / 5.0f));
				int height = noiseValue * MAX_HEIGHT / 2;
				while (height > -1)
				{
					int chunkYIndex = height / 16;
					int chunkXIndex = (int)inFovOffset.x;
					int chunkZIndex = (int)inFovOffset.z;

					int inChunkX = (int)noiseX % 16;
					int inChunkZ = (int)noiseZ % 16;
					if (chunkOffset.x < 0)
						inChunkX = (int)(noiseX - beginX);
					unsigned int inChunkY = height % 16;
					height--;
				}
			}
		}
		return playerHeight;
	}

	static void shiftChunks(Chunk* loadedChunks[WIDTH][HEIGHT][DEPTH], int rotateType)
	{
		switch (rotateType)
		{
		case RIGHT:
		{
			for (int x = WIDTH - 1; x > 0; x--)
				for (int y = 0; y < HEIGHT; y++)
					for (int z = 0; z < DEPTH; z++)
						loadedChunks[x][y][z] = loadedChunks[x - 1][y][z];

			for (int y = 0; y < HEIGHT; y++)
				for (int z = 0; z < DEPTH; z++)
				{
					glm::vec3 neighbPos = loadedChunks[1][y][z]->getChunkPos();
					loadedChunks[0][y][z] = new Chunk(neighbPos - glm::vec3(1.0f,0.0f,0.0f));
				}

			break;
		}
		case LEFT:
		{
			for (int x = 1; x < WIDTH; x++)
				for (int y = 0; y < HEIGHT; y++)
					for (int z = 0; z < DEPTH; z++)
						loadedChunks[x - 1][y][z] = loadedChunks[x][y][z];

	
			break;
		}
		default:
			break;
		}
	}
};