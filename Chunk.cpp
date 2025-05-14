#include "Chunk.h"
#include "Block.h"
#include <chrono>
#include <iostream>
#include "glad/glad.h"
#include "ChunkGenerator.h"


Chunk::Chunk()
{
	initialized = false;
	vertexData = new std::vector<unsigned int>;
	chunkPos = glm::vec3(0);
	renderedFaces = 0;
	for (int z = 0; z < 16; z++)
		for (int y = 0; y < 16; y++)
			for (int x = 0; x < 16; x++)
				blocks[x][y][z] = AIR;
}

Chunk::Chunk(FastNoiseLite& noise,const glm::vec3& worldPos)
{
	initialized = false;
	vertexData = new std::vector<unsigned int>;
	chunkPos = glm::vec3(0);
	renderedFaces = 0;
	unsigned char heightMap[16][16];
	for (int x = 0; x < 16; x++)
		for (int z = 0; z < 16; z++)
		{
			float fX = (float)x;
			float fZ = (float)z;
			float noiseValue = noise.GetNoise(fX, fZ);
			unsigned char normalizedHeight = ((unsigned int)(noiseValue * 100) % 16);
			heightMap[x][z] = normalizedHeight/2;
		}

	for (int x = 0; x < 16; x++)
		for (int z = 0; z < 16; z++)
			for (int y = 0; y < 16; y++)
				if (y <= heightMap[x][z])
					blocks[x][y][z] = DIRT;
				else
					blocks[x][y][z] = AIR;
				
}

Chunk::Chunk(const glm::vec3& pos)
{
	initialized = false;
	vertexData = new std::vector<unsigned int>;
	chunkPos = pos;
	renderedFaces = 0;
	for (int z = 0; z < 16; z++)
		for (int y = 0; y < 16; y++)
			for (int x = 0; x < 16; x++)
				blocks[x][y][z] = AIR;
}

Chunk::Chunk(const glm::vec3& pos,int full)
{
	initialized = false;
	vertexData = new std::vector<unsigned int>;
	chunkPos = glm::vec3(0);
	renderedFaces = 0;
	for (int z = 0; z < 16; z++)
		for (int y = 0; y < 16; y++)
			for (int x = 0; x < 16; x++)
				blocks[x][y][z] = DIRT;
}

void Chunk::setBlock(const glm::vec3& pos, const unsigned char& block)
{
	unsigned int x = pos.x;
	unsigned int y = pos.y;
	unsigned int z = pos.z;
	blocks[x][y][z] = block;
}

void Chunk::init()
{
	m_chunkVAO = VAO();
	VertexFormat<unsigned int> format({ 1 });
	renderedFaces = vertexData->size();
	if (renderedFaces)
	{
		m_chunkVBO = VBO<unsigned int>(*vertexData, format, true);
		delete vertexData;
		vertexData = nullptr;
		m_chunkVAO.unbind();
		m_chunkVBO.unbind();
	}
}

unsigned char Chunk::getBlockAt(const unsigned int& x, const unsigned int& y, const unsigned int& z)
{
	if (x >= 0 && x <= 15 && y >= 0 && y <= 15 && z >= 0 && z <= 15)
	{
		unsigned char block = blocks[x][y][z];
		return block;
	}
	unsigned char dirtBlock = AIR;
	return dirtBlock;
}

Chunk::~Chunk(){}

static std::vector<Chunk*> generateAdjacentChunks(const glm::vec3& centerPos,FastNoiseLite& noise)
{
	std::vector<Chunk*> result;
	glm::vec3 adjPos[6] =
	{
		centerPos + glm::vec3(-1.0f,0.0f,0.0f), // left
		centerPos + glm::vec3(1.0f,0.0f,0.0f), // right
		centerPos + glm::vec3(0.0f,1.0f,0.0f), // top
		centerPos + glm::vec3(0.0f,-1.0f,0.0f), // bottom
		centerPos + glm::vec3(0.0f,0.0f,1.0f), // front
		centerPos + glm::vec3(0.0f,0.0f,-1.0f) // back
	};

	for (int i = 0; i < 6; i++)
		result.push_back(ChunkGenerator::generateChunk(adjPos[i], noise));
	return result;
}

void Chunk::cullFaces(Chunk* left, Chunk* right, Chunk* top, Chunk* bottom, Chunk* front, Chunk* back)
{
	// bottom left back

	if (blocks[0][0][0] != AIR)
	{
		if (!left || left->getBlockAt(15, 0, 0) == AIR)
			vertexData->push_back(Block::getFace(LEFT, 0, 0, 0));
		if (!bottom || bottom->getBlockAt(0, 15, 0) == AIR)
			vertexData->push_back(Block::getFace(BOTTOM, 0, 0, 0));
		if (!back || back->getBlockAt(0, 0, 15) == AIR)
			vertexData->push_back(Block::getFace(BACK, 0, 0, 0));

		unsigned char topBlock = getBlockAt(0, 1, 0);
		unsigned char frontBlock = getBlockAt(0, 0, 1);
		unsigned char rightBlock = getBlockAt(1, 0, 0);
		if (topBlock == AIR)
			vertexData->push_back(Block::getFace(TOP, 0, 0, 0));
		if (frontBlock == AIR)
			vertexData->push_back(Block::getFace(FRONT, 0, 0, 0));
		if (rightBlock == AIR)
			vertexData->push_back(Block::getFace(RIGHT, 0, 0, 0));
	}

	// bottom left front
	if (blocks[0][0][15] != AIR)
	{
		if (!left || left->getBlockAt(15, 0, 15) == AIR)
			vertexData->push_back(Block::getFace(LEFT, 0, 0, 15));
		if (!bottom || bottom->getBlockAt(0, 15, 15) == AIR)
			vertexData->push_back(Block::getFace(BOTTOM, 0, 0, 15));
		if (!front || front->getBlockAt(0, 0, 0) == AIR)
			vertexData->push_back(Block::getFace(FRONT, 0, 0, 15));

		unsigned char topBlock = getBlockAt(0, 1, 15);
		unsigned char backBlock = getBlockAt(0, 0, 14);
		unsigned char rightBlock = getBlockAt(1, 0, 15);
		if (topBlock == AIR)
			vertexData->push_back(Block::getFace(TOP, 0, 0, 15));
		if (backBlock == AIR)
			vertexData->push_back(Block::getFace(BACK, 0, 0, 15));
		if (rightBlock == AIR)
			vertexData->push_back(Block::getFace(RIGHT, 0, 0, 15));
	}

	// top left back
	if (blocks[0][15][0] != AIR)
	{
		if (!left || left->getBlockAt(15, 15, 0) == AIR)
			vertexData->push_back(Block::getFace(LEFT, 0, 15, 0));
		if (!top || top->getBlockAt(0, 0, 0) == AIR)
			vertexData->push_back(Block::getFace(TOP, 0, 15, 0));
		if (!back || back->getBlockAt(0, 15, 15) == AIR)
			vertexData->push_back(Block::getFace(BACK, 0, 15, 0));

		unsigned char bottomBlock = getBlockAt(0, 14, 0);
		unsigned char frontBlock = getBlockAt(0, 15, 1);
		unsigned char rightBlock = getBlockAt(1, 15, 0);
		if (bottomBlock == AIR)
			vertexData->push_back(Block::getFace(BOTTOM, 0, 15, 0));
		if (frontBlock == AIR)
			vertexData->push_back(Block::getFace(FRONT, 0, 15, 0));
		if (rightBlock == AIR)
			vertexData->push_back(Block::getFace(RIGHT, 0, 15, 0));
	}

	//top left front
	if (blocks[0][15][15] != AIR)
	{
		if (!left || left->getBlockAt(15, 15, 15) == AIR)
			vertexData->push_back(Block::getFace(LEFT, 0, 15, 15));
		if (!top || top->getBlockAt(0, 0, 15) == AIR)
			vertexData->push_back(Block::getFace(TOP, 0, 15, 15));
		if (!front || front->getBlockAt(0, 15, 0) == AIR)
			vertexData->push_back(Block::getFace(FRONT, 0, 15, 15));

		unsigned char bottomBlock = getBlockAt(0, 14, 15);
		unsigned char backBlock = getBlockAt(0, 15, 14);
		unsigned char rightBlock = getBlockAt(1, 15, 15);
		if (bottomBlock == AIR)
			vertexData->push_back(Block::getFace(BOTTOM, 0, 15, 15));
		if (backBlock == AIR)
			vertexData->push_back(Block::getFace(BACK, 0, 15, 15));
		if (rightBlock == AIR)
			vertexData->push_back(Block::getFace(RIGHT, 0, 15, 15));
	}

	////////////////////////////////////////////////////

	// bottom RIGHT back

	if (blocks[15][0][0] != AIR)
	{
		if (!right || right->getBlockAt(0, 0, 0) == AIR)
			vertexData->push_back(Block::getFace(RIGHT, 15, 0, 0));
		if (!bottom || bottom->getBlockAt(15, 15, 0) == AIR)
			vertexData->push_back(Block::getFace(BOTTOM, 15, 0, 0));
		if (!back || back->getBlockAt(15, 0, 15) == AIR)
			vertexData->push_back(Block::getFace(BACK, 15, 0, 0));

		unsigned char topBlock = getBlockAt(15, 1, 0);
		unsigned char frontBlock = getBlockAt(15, 0, 1);
		unsigned char leftBlock = getBlockAt(14, 0, 0);
		if (topBlock == AIR)
			vertexData->push_back(Block::getFace(TOP, 15, 0, 0));
		if (frontBlock == AIR)
			vertexData->push_back(Block::getFace(FRONT, 15, 0, 0));
		if (leftBlock == AIR)
			vertexData->push_back(Block::getFace(LEFT, 15, 0, 0));
	}

	// bottom RIGHT front
	if (blocks[15][0][15] != AIR)
	{
		if (!right || right->getBlockAt(0, 0, 15) == AIR)
			vertexData->push_back(Block::getFace(RIGHT, 15, 0, 15));
		if (!bottom || bottom->getBlockAt(15, 15, 15) == AIR)
			vertexData->push_back(Block::getFace(BOTTOM, 15, 0, 15));
		if (!front || front->getBlockAt(15, 0, 0) == AIR)
			vertexData->push_back(Block::getFace(FRONT, 15, 0, 15));

		unsigned char topBlock = getBlockAt(15, 1, 15);
		unsigned char backBlock = getBlockAt(15, 0, 14);
		unsigned char leftBlock = getBlockAt(14, 0, 15);
		if (topBlock == AIR)
			vertexData->push_back(Block::getFace(TOP, 15, 0, 15));
		if (backBlock == AIR)
			vertexData->push_back(Block::getFace(BACK, 15, 0, 15));
		if (leftBlock == AIR)
			vertexData->push_back(Block::getFace(LEFT, 15, 0, 15));
	}

	// top RIGHT back
	if (blocks[15][15][0] != AIR)
	{
		if (!right || right->getBlockAt(0, 15, 0) == AIR)
			vertexData->push_back(Block::getFace(RIGHT, 15, 15, 0));
		if (!top || top->getBlockAt(15, 0, 0) == AIR)
			vertexData->push_back(Block::getFace(TOP, 15, 15, 0));
		if (!back || back->getBlockAt(15, 15, 15) == AIR)
			vertexData->push_back(Block::getFace(BACK, 15, 15, 0));

		unsigned char bottomBlock = getBlockAt(15, 14, 0);
		unsigned char frontBlock = getBlockAt(15, 15, 1);
		unsigned char leftBlock = getBlockAt(14, 15, 0);
		if (bottomBlock == AIR)
			vertexData->push_back(Block::getFace(BOTTOM, 15, 15, 0));
		if (frontBlock == AIR)
			vertexData->push_back(Block::getFace(FRONT, 15, 15, 0));
		if (leftBlock == AIR)
			vertexData->push_back(Block::getFace(LEFT, 15, 15, 0));
	}

	//top RIGHT front
	if (blocks[15][15][15] != AIR)
	{
		if (!right || right->getBlockAt(0, 15, 15) == AIR)
			vertexData->push_back(Block::getFace(RIGHT, 15, 15, 15));
		if (!top || top->getBlockAt(15, 0, 15) == AIR)
			vertexData->push_back(Block::getFace(TOP, 15, 15, 15));
		if (!front || front->getBlockAt(15, 15, 0) == AIR)
			vertexData->push_back(Block::getFace(FRONT, 15, 15, 15));

		unsigned char bottomBlock = getBlockAt(15, 14, 15);
		unsigned char backBlock = getBlockAt(15, 15, 14);
		unsigned char leftBlock = getBlockAt(14, 15, 15);
		if (bottomBlock == AIR)
			vertexData->push_back(Block::getFace(BOTTOM, 15, 15, 15));
		if (backBlock == AIR)
			vertexData->push_back(Block::getFace(BACK, 15, 15, 15));
		if (leftBlock == AIR)
			vertexData->push_back(Block::getFace(LEFT, 15, 15, 15));
	}

	// THIS COULD BE DONE IN PARRALEL : TO DO: MULTIHREADING IN THE FUTURE !!!
	// ALL OF THIS !! CALCULATION FOR CORNERS // EDGES AND FOR EVERYTHING ELSE COULD BE DONE IN PARRALEL
	// THREADS FOR CORNERS, THREADS FOR EDGE STRIPS AND THREADS FOR INTERIOR OF THE CHUNK!!
	// MAYBE HUGE PERFORMANCE GAIN
	for (int z = 1; z < 15; z++)
	{
		// bottom left strip
		if (blocks[0][0][z] != AIR)
		{
			unsigned char topBlock = getBlockAt(0, 1, z);
			unsigned char backBlock = getBlockAt(0, 0, z - 1);
			unsigned char frontBlock = getBlockAt(0, 0, z + 1);
			unsigned char rightBlock = getBlockAt(1, 0, z);

			if (topBlock == AIR)
				vertexData->push_back(Block::getFace(TOP, 0, 0, z));
			if (backBlock == AIR)
				vertexData->push_back(Block::getFace(BACK, 0, 0, z));
			if (rightBlock == AIR)
				vertexData->push_back(Block::getFace(RIGHT, 0, 0, z));
			if (frontBlock == AIR)
				vertexData->push_back(Block::getFace(FRONT, 0, 0, z));
			if(!left || left->getBlockAt(15,0,z) == AIR)
				vertexData->push_back(Block::getFace(LEFT, 0, 0, z));
			if (!bottom || bottom->getBlockAt(0, 15, z) == AIR)
				vertexData->push_back(Block::getFace(BOTTOM, 0, 0, z));

		}
		
		//bottom right strip
		if (blocks[15][0][z] != AIR)
		{
			unsigned char topBlock = getBlockAt(15, 1, z);
			unsigned char backBlock = getBlockAt(15, 0, z - 1);
			unsigned char frontBlock = getBlockAt(15, 0, z + 1);
			unsigned char leftBlock = getBlockAt(14, 0, z);

			if (topBlock == AIR)
				vertexData->push_back(Block::getFace(TOP, 15, 0, z));
			if (backBlock == AIR)
				vertexData->push_back(Block::getFace(BACK, 15, 0, z));
			if (leftBlock == AIR)
				vertexData->push_back(Block::getFace(LEFT, 15, 0, z));
			if (frontBlock == AIR)
				vertexData->push_back(Block::getFace(FRONT, 15, 0, z));
			if (!right || right->getBlockAt(0, 0, z) == AIR)
				vertexData->push_back(Block::getFace(RIGHT, 15, 0, z));
			if (!bottom || bottom->getBlockAt(15, 15, z) == AIR)
				vertexData->push_back(Block::getFace(BOTTOM, 15, 0, z));
		}

		// top left strip
		if (blocks[0][15][z] != AIR)
		{
			unsigned char bottomBlock = getBlockAt(0, 14, z);
			unsigned char backBlock = getBlockAt(0, 15, z - 1);
			unsigned char frontBlock = getBlockAt(0, 15, z + 1);
			unsigned char rightBlock = getBlockAt(1, 15, z);

			if (bottomBlock == AIR)
				vertexData->push_back(Block::getFace(BOTTOM,0, 15, z));
			if (backBlock == AIR)
				vertexData->push_back(Block::getFace(BACK,0, 15, z));
			if (rightBlock == AIR)
				vertexData->push_back(Block::getFace(RIGHT, 0, 15, z));
			if (frontBlock == AIR)
				vertexData->push_back(Block::getFace(FRONT, 0, 15, z));
			if (!left || left->getBlockAt(15, 15, z) == AIR)
				vertexData->push_back(Block::getFace(LEFT, 0, 15, z));
			if (!top || top->getBlockAt(0, 0 , z) == AIR)
				vertexData->push_back(Block::getFace(TOP, 0, 15, z));
		}

		//top right strip
		if (blocks[15][15][z] != AIR)
		{
			unsigned char bottomBlock = getBlockAt(15, 14, z);
			unsigned char backBlock = getBlockAt(15, 15, z - 1);
			unsigned char frontBlock = getBlockAt(15, 15, z + 1);
			unsigned char leftBlock = getBlockAt(14, 15, z);

			if (bottomBlock == AIR)
				vertexData->push_back(Block::getFace(BOTTOM, 15, 15, z));
			if (backBlock == AIR)
				vertexData->push_back(Block::getFace(BACK, 15, 15, z));
			if (leftBlock == AIR)
				vertexData->push_back(Block::getFace(LEFT, 15, 15, z));
			if (frontBlock == AIR)
				vertexData->push_back(Block::getFace(FRONT, 15, 15, z));
			if (!right || right->getBlockAt(0, 15, z) == AIR)
				vertexData->push_back(Block::getFace(RIGHT, 15, 15, z));
			if (!top || top->getBlockAt(15, 0, z) == AIR)
				vertexData->push_back(Block::getFace(TOP, 15, 15, z));
		}
	}

	for (int x = 1; x < 15; x++)
	{
		// bottom back strip
		if (blocks[x][0][0] != AIR)
		{
			unsigned char frontBlock = getBlockAt(x, 0, 1);
			unsigned char leftBlock = getBlockAt(x - 1, 0, 0);
			unsigned char rightBlock = getBlockAt(x + 1, 0, 0);
			unsigned char topBlock = getBlockAt(x, 1, 0);
			if (frontBlock == AIR)
				vertexData->push_back(Block::getFace(FRONT, x, 0, 0));
			if(leftBlock == AIR)
				vertexData->push_back(Block::getFace(LEFT, x, 0, 0));
			if(rightBlock == AIR)
				vertexData->push_back(Block::getFace(RIGHT, x, 0, 0));
			if(topBlock == AIR)
				vertexData->push_back(Block::getFace(TOP, x, 0, 0));
			if(!bottom || bottom->getBlockAt(x,15,0) == AIR)
				vertexData->push_back(Block::getFace(BOTTOM, x, 0, 0));
			if (!back || back->getBlockAt(x, 0, 15) == AIR)
				vertexData->push_back(Block::getFace(BACK, x, 0, 0));
		}
		// bottom front strip
		if (blocks[x][0][15] != AIR)
		{
			unsigned char backBlock = getBlockAt(x, 0, 14);
			unsigned char leftBlock = getBlockAt(x - 1, 0, 15);
			unsigned char rightBlock = getBlockAt(x + 1, 0, 15);
			unsigned char topBlock = getBlockAt(x, 1, 15);
			if (backBlock == AIR)
				vertexData->push_back(Block::getFace(BACK, x, 0, 15));
			if (leftBlock == AIR)
				vertexData->push_back(Block::getFace(LEFT, x, 0, 15));
			if (rightBlock == AIR)
				vertexData->push_back(Block::getFace(RIGHT, x, 0, 15));
			if (topBlock == AIR)
				vertexData->push_back(Block::getFace(TOP, x, 0, 15));
			if (!bottom || bottom->getBlockAt(x, 15, 15) == AIR)
				vertexData->push_back(Block::getFace(BOTTOM, x, 0, 15));
			if (!front || front->getBlockAt(x, 0, 0) == AIR)
				vertexData->push_back(Block::getFace(FRONT, x, 0, 15));
		}
		//top back strip
		if (blocks[x][15][0] != AIR)
		{
			unsigned char frontBlock = getBlockAt(x, 15, 1);
			unsigned char leftBlock = getBlockAt(x - 1, 15, 0);
			unsigned char rightBlock = getBlockAt(x + 1, 15, 0);
			unsigned char bottomBlock = getBlockAt(x, 14, 0);
			if (frontBlock == AIR)
				vertexData->push_back(Block::getFace(FRONT, x, 15, 0));
			if (leftBlock == AIR)
				vertexData->push_back(Block::getFace(LEFT, x, 15, 0));
			if (rightBlock == AIR)
				vertexData->push_back(Block::getFace(RIGHT, x, 15, 0));
			if (bottomBlock == AIR)
				vertexData->push_back(Block::getFace(BOTTOM, x, 15, 0));
			if (!top || top->getBlockAt(x, 0, 0) == AIR)
				vertexData->push_back(Block::getFace(TOP, x, 15, 0));
			if (!back || back->getBlockAt(x, 15, 15) == AIR)
				vertexData->push_back(Block::getFace(BACK, x, 15, 0));
		}
		// top front strip
		if (blocks[x][15][15] != AIR)
		{
			unsigned char backBlock = getBlockAt(x, 15, 14);
			unsigned char leftBlock = getBlockAt(x - 1, 15, 15);
			unsigned char rightBlock = getBlockAt(x + 1, 15, 15);
			unsigned char bottomBlock = getBlockAt(x, 14, 15);
			if (bottomBlock == AIR)
				vertexData->push_back(Block::getFace(BOTTOM, x, 15, 15));
			if (leftBlock == AIR)
				vertexData->push_back(Block::getFace(LEFT, x, 15, 15));
			if (rightBlock == AIR)
				vertexData->push_back(Block::getFace(RIGHT, x, 15, 15));
			if (backBlock == AIR)
				vertexData->push_back(Block::getFace(BACK, x, 15, 15));
			if (!top || top->getBlockAt(x, 0, 15) == AIR)
				vertexData->push_back(Block::getFace(TOP, x, 15, 15));
			if (!front || front->getBlockAt(x, 15, 0) == AIR)
				vertexData->push_back(Block::getFace(FRONT, x, 15, 15));
		}
	}

	for (int y = 1; y < 15; y++)
	{
		//left back strip
		if (blocks[0][y][0] != AIR)
		{
			unsigned char rightBlock = getBlockAt(1, y, 0);
			unsigned char topBlock = getBlockAt(0, y + 1, 0);
			unsigned char bottomBlock = getBlockAt(0, y - 1, 0);
			unsigned char frontBlock = getBlockAt(0, y, 1);

			if (rightBlock == AIR)
				vertexData->push_back(Block::getFace(RIGHT, 0, y, 0));
			if (topBlock == AIR)
				vertexData->push_back(Block::getFace(TOP, 0, y, 0));
			if (bottomBlock == AIR)
				vertexData->push_back(Block::getFace(BOTTOM, 0, y, 0));
			if (frontBlock == AIR)
				vertexData->push_back(Block::getFace(FRONT, 0, y, 0));
			if (!left || left->getBlockAt(15, y, 0) == AIR)
				vertexData->push_back(Block::getFace(LEFT, 0, y, 0));
			if(!back || back->getBlockAt(0,y,15) == AIR)
				vertexData->push_back(Block::getFace(BACK, 0, y, 0));
		}
		//right back strip
		if (blocks[15][y][0] != AIR)
		{
			unsigned char leftBlock = getBlockAt(14, y, 0);
			unsigned char topBlock = getBlockAt(15, y + 1, 0);
			unsigned char bottomBlock = getBlockAt(15, y - 1, 0);
			unsigned char frontBlock = getBlockAt(15, y, 1);

			if (leftBlock == AIR)
				vertexData->push_back(Block::getFace(LEFT, 15, y, 0));
			if (topBlock == AIR)
				vertexData->push_back(Block::getFace(TOP, 15, y, 0));
			if (bottomBlock == AIR)
				vertexData->push_back(Block::getFace(BOTTOM, 15, y, 0));
			if (frontBlock == AIR)
				vertexData->push_back(Block::getFace(FRONT, 15, y, 0));
			if (!right || right->getBlockAt(0, y, 0) == AIR)
				vertexData->push_back(Block::getFace(RIGHT, 15, y, 0));
			if (!back || back->getBlockAt(15, y, 15) == AIR)
				vertexData->push_back(Block::getFace(BACK, 15, y, 0));
		}
		//left front strip
		if (blocks[0][y][15] != AIR)
		{
			unsigned char rightBlock = getBlockAt(1, y, 15);
			unsigned char topBlock = getBlockAt(0, y + 1, 15);
			unsigned char bottomBlock = getBlockAt(0, y - 1, 15);
			unsigned char backBlock = getBlockAt(0, y, 14);

			if (rightBlock == AIR)
				vertexData->push_back(Block::getFace(RIGHT, 0, y, 15));
			if (topBlock == AIR)
				vertexData->push_back(Block::getFace(TOP, 0, y, 15));
			if (bottomBlock == AIR)
				vertexData->push_back(Block::getFace(BOTTOM, 0, y, 15));
			if (backBlock == AIR)
				vertexData->push_back(Block::getFace(BACK, 0, y, 15));
			if (!left || left->getBlockAt(15, y, 15) == AIR)
				vertexData->push_back(Block::getFace(LEFT, 0, y, 15));
			if (!front || front->getBlockAt(0, y, 0) == AIR)
				vertexData->push_back(Block::getFace(FRONT, 0, y, 15));
		}
		//right front strip
		if (blocks[15][y][15] != AIR)
		{
			unsigned char leftBlock = getBlockAt(14, y, 15);
			unsigned char topBlock = getBlockAt(15, y + 1, 15);
			unsigned char bottomBlock = getBlockAt(15, y - 1, 15);
			unsigned char backBlock = getBlockAt(15, y, 14);

			if (leftBlock == AIR)
				vertexData->push_back(Block::getFace(LEFT, 15, y, 15));
			if (topBlock == AIR)
				vertexData->push_back(Block::getFace(TOP, 15, y, 15));
			if (bottomBlock == AIR)
				vertexData->push_back(Block::getFace(BOTTOM, 15, y, 15));
			if (backBlock == AIR)
				vertexData->push_back(Block::getFace(BACK, 15, y, 15));
			if (!right || right->getBlockAt(0, y, 15) == AIR)
				vertexData->push_back(Block::getFace(RIGHT, 15, y, 15));
			if (!front || front->getBlockAt(15, y, 0) == AIR)
				vertexData->push_back(Block::getFace(FRONT, 15, y, 15));
		}
	}

	//faces
	if (left)
	{
		int x = 0;
		for (int z = 1; z < 15; z++)
		{
			for (int y = 1; y < 15; y++)
			{
				unsigned char currChunkBlock = blocks[x][y][z];
				if (currChunkBlock == AIR)
					continue;
				unsigned char leftChunkBlock = left->getBlockAt(15-x, y, z);

				unsigned char topBlock = getBlockAt(x, y + 1, z);
				unsigned char bottomBlock = getBlockAt(x, y - 1, z);
				unsigned char frontBlock = getBlockAt(x, y, z+1);
				unsigned char backBlock = getBlockAt(x, y, z-1);
				unsigned char rightBlock = getBlockAt(x+1, y, z);

				if (leftChunkBlock == AIR)
					vertexData->push_back(Block::getFace(LEFT, x, y, z));
				if(topBlock == AIR)
					vertexData->push_back(Block::getFace(TOP, x, y, z));
				if (bottomBlock == AIR)
					vertexData->push_back(Block::getFace(BOTTOM, x, y, z));
				if (frontBlock == AIR)
					vertexData->push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					vertexData->push_back(Block::getFace(BACK, x, y, z));
				if(rightBlock == AIR)
					vertexData->push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}
	else
	{
		int x = 0;
		for (int z = 1; z < 15; z++)
		{
			for (int y = 1; y < 15; y++)
			{
				if (blocks[x][y][z] == AIR)
					continue;
				unsigned char topBlock = getBlockAt(x, y + 1, z);
				unsigned char bottomBlock = getBlockAt(x, y - 1, z);
				unsigned char frontBlock = getBlockAt(x, y, z + 1);
				unsigned char backBlock = getBlockAt(x, y, z - 1);
				unsigned char rightBlock = getBlockAt(x + 1, y, z);
				vertexData->push_back(Block::getFace(LEFT, x, y, z));

				if (topBlock == AIR)
					vertexData->push_back(Block::getFace(TOP, x, y, z));
				if (bottomBlock == AIR)
					vertexData->push_back(Block::getFace(BOTTOM, x, y, z));
				if (frontBlock == AIR)
					vertexData->push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					vertexData->push_back(Block::getFace(BACK, x, y, z));
				if (rightBlock == AIR)
					vertexData->push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}

	if (right)
	{
		int x = 15;
		for (int z = 1; z < 15; z++)
		{
			for (int y = 1; y < 15; y++)
			{
				unsigned char currChunkBlock = blocks[x][y][z];
				if (currChunkBlock == AIR)
					continue;
				unsigned char rightChunkBlock = right->getBlockAt(15-x, y, z);

				unsigned char topBlock = getBlockAt(x, y + 1, z);
				unsigned char bottomBlock = getBlockAt(x, y - 1, z);
				unsigned char frontBlock = getBlockAt(x, y, z + 1);
				unsigned char backBlock = getBlockAt(x, y, z - 1);
				unsigned char leftBlock = getBlockAt(x - 1, y, z);

				if (rightChunkBlock == AIR)
					vertexData->push_back(Block::getFace(RIGHT, x, y, z));
				if (topBlock == AIR)
					vertexData->push_back(Block::getFace(TOP, x, y, z));
				if (bottomBlock == AIR)
					vertexData->push_back(Block::getFace(BOTTOM, x, y, z));
				if (frontBlock == AIR)
					vertexData->push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					vertexData->push_back(Block::getFace(BACK, x, y, z));
				if (leftBlock == AIR)
					vertexData->push_back(Block::getFace(LEFT, x, y, z));
			}
		}
	}
	else
	{
		int x = 15;
		for (int z = 1; z < 15; z++)
		{
			for (int y = 1; y < 15; y++)
			{
				if (blocks[x][y][z] == AIR)
					continue;
				unsigned char topBlock = getBlockAt(x, y + 1, z);
				unsigned char bottomBlock = getBlockAt(x, y - 1, z);
				unsigned char frontBlock = getBlockAt(x, y, z + 1);
				unsigned char backBlock = getBlockAt(x, y, z - 1);
				unsigned char leftBlock = getBlockAt(x - 1, y, z);
				vertexData->push_back(Block::getFace(RIGHT, x, y, z));

				if (topBlock == AIR)
					vertexData->push_back(Block::getFace(TOP, x, y, z));
				if (bottomBlock == AIR)
					vertexData->push_back(Block::getFace(BOTTOM, x, y, z));
				if (frontBlock == AIR)
					vertexData->push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					vertexData->push_back(Block::getFace(BACK, x, y, z));
				if (leftBlock == AIR)
					vertexData->push_back(Block::getFace(LEFT, x, y, z));
			}
		}
	}

	if(bottom)
	{
		int y = 0;
		for (int x = 1; x < 15; x++)
		{
			for (int z = 1; z < 15; z++)
			{
				unsigned char currChunkBlock = blocks[x][y][z];
				if (currChunkBlock == AIR)
					continue;
				unsigned char bottomChunkBlock = bottom->getBlockAt(x,15-y, z);

				unsigned char topBlock = getBlockAt(x, y + 1, z);
				unsigned char frontBlock = getBlockAt(x, y, z + 1);
				unsigned char backBlock = getBlockAt(x, y, z - 1);
				unsigned char leftBlock = getBlockAt(x - 1, y, z);
				unsigned char rightBlock = getBlockAt(x+1, y, z);

				if (bottomChunkBlock == AIR)
					vertexData->push_back(Block::getFace(BOTTOM, x, y, z));
				if (topBlock == AIR)
					vertexData->push_back(Block::getFace(TOP, x, y, z));
				if (leftBlock == AIR)
					vertexData->push_back(Block::getFace(LEFT, x, y, z));
				if (frontBlock == AIR)
					vertexData->push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					vertexData->push_back(Block::getFace(BACK, x, y, z));
				if (rightBlock == AIR)
					vertexData->push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}
	else
	{
		int y = 0;
		for (int x = 1; x < 15; x++)
		{
			for (int z = 1; z < 15; z++)
			{
				if (blocks[x][y][z] == AIR)
					continue;
				unsigned char topBlock = getBlockAt(x, y + 1, z);
				unsigned char frontBlock = getBlockAt(x, y, z + 1);
				unsigned char backBlock = getBlockAt(x, y, z - 1);
				unsigned char leftBlock = getBlockAt(x - 1, y, z);
				unsigned char rightBlock = getBlockAt(x+1, y, z);
				vertexData->push_back(Block::getFace(BOTTOM, x, y, z));

				if (topBlock == AIR)
					vertexData->push_back(Block::getFace(TOP, x, y, z));
				if (frontBlock == AIR)
					vertexData->push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					vertexData->push_back(Block::getFace(BACK, x, y, z));
				if (leftBlock == AIR)
					vertexData->push_back(Block::getFace(LEFT, x, y, z));
				if (rightBlock == AIR)
					vertexData->push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}

	if (top)
	{
		int y = 15;
		for (int x = 1; x < 15; x++)
		{
			for (int z = 1; z < 15; z++)
			{
				unsigned char currChunkBlock = blocks[x][y][z];
				if (currChunkBlock == AIR)
					continue;
				unsigned char topChunkBlock = top->getBlockAt(x, 15 - y, z);

				unsigned char bottomBlock = getBlockAt(x, y - 1, z);
				unsigned char frontBlock = getBlockAt(x, y, z + 1);
				unsigned char backBlock = getBlockAt(x, y, z - 1);
				unsigned char leftBlock = getBlockAt(x - 1, y, z);
				unsigned char rightBlock = getBlockAt(x + 1, y, z);

				if (topChunkBlock == AIR)
					vertexData->push_back(Block::getFace(TOP, x, y, z));
				if (bottomBlock == AIR)
					vertexData->push_back(Block::getFace(BOTTOM, x, y, z));
				if (leftBlock == AIR)
					vertexData->push_back(Block::getFace(LEFT, x, y, z));
				if (frontBlock == AIR)
					vertexData->push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					vertexData->push_back(Block::getFace(BACK, x, y, z));
				if (rightBlock == AIR)
					vertexData->push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}
	else
	{
		int y = 15;
		for (int x = 1; x < 15; x++)
		{
			for (int z = 1; z < 15; z++)
			{
				if (blocks[x][y][z] == AIR)
					continue;
				unsigned char bottomBlock = getBlockAt(x, y - 1, z);
				unsigned char frontBlock = getBlockAt(x, y, z + 1);
				unsigned char backBlock = getBlockAt(x, y, z - 1);
				unsigned char leftBlock = getBlockAt(x - 1, y, z);
				unsigned char rightBlock = getBlockAt(x + 1, y, z);
				vertexData->push_back(Block::getFace(TOP, x, y, z));

				if (bottomBlock == AIR)
					vertexData->push_back(Block::getFace(BOTTOM, x, y, z));
				if (frontBlock == AIR)
					vertexData->push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					vertexData->push_back(Block::getFace(BACK, x, y, z));
				if (leftBlock == AIR)
					vertexData->push_back(Block::getFace(LEFT, x, y, z));
				if (rightBlock == AIR)
					vertexData->push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}

	if (back)
	{
		int z = 0;
		for (int x = 1; x < 15; x++)
		{
			for (int y = 1; y < 15; y++)
			{
				unsigned char currChunkBlock = blocks[x][y][z];
				if (currChunkBlock == AIR)
					continue;
				unsigned char backChunkBlock = back->getBlockAt(x,y, 15-z);

				unsigned char bottomBlock = getBlockAt(x, y - 1, z);
				unsigned char topBlock = getBlockAt(x, y + 1, z);
				unsigned char frontBlock = getBlockAt(x, y, z + 1);
				unsigned char leftBlock = getBlockAt(x - 1, y, z);
				unsigned char rightBlock = getBlockAt(x + 1, y, z);

				if (backChunkBlock == AIR)
					vertexData->push_back(Block::getFace(BACK, x, y, z));
				if (bottomBlock == AIR)
					vertexData->push_back(Block::getFace(BOTTOM, x, y, z));
				if (leftBlock == AIR)
					vertexData->push_back(Block::getFace(LEFT, x, y, z));
				if (frontBlock == AIR)
					vertexData->push_back(Block::getFace(FRONT, x, y, z));
				if (topBlock == AIR)
					vertexData->push_back(Block::getFace(TOP, x, y, z));
				if (rightBlock == AIR)
					vertexData->push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}
	else
	{
		int z = 0;
		for (int x = 1; x < 15; x++)
		{
			for (int y = 1; y < 15; y++)
			{
				if (blocks[x][y][z] == AIR)
					continue;
				unsigned char bottomBlock = getBlockAt(x, y - 1, z);
				unsigned char topBlock = getBlockAt(x, y+1, z);
				unsigned char frontBlock = getBlockAt(x, y, z + 1);
				unsigned char leftBlock = getBlockAt(x - 1, y, z);
				unsigned char rightBlock = getBlockAt(x + 1, y, z);
				vertexData->push_back(Block::getFace(BACK, x, y, z));

				if (bottomBlock == AIR)
					vertexData->push_back(Block::getFace(BOTTOM, x, y, z));
				if (frontBlock == AIR)
					vertexData->push_back(Block::getFace(FRONT, x, y, z));
				if (topBlock == AIR)
					vertexData->push_back(Block::getFace(TOP, x, y, z));
				if (leftBlock == AIR)
					vertexData->push_back(Block::getFace(LEFT, x, y, z));
				if (rightBlock == AIR)
					vertexData->push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}

	if (front)
	{
		int z = 15;
		for (int x = 1; x < 15; x++)
		{
			for (int y = 1; y < 15; y++)
			{
				unsigned char currChunkBlock = blocks[x][y][z];
				if (currChunkBlock == AIR)
					continue;
				unsigned char frontChunkBlock = front->getBlockAt(x, y, 15 - z);

				unsigned char bottomBlock = getBlockAt(x, y - 1, z);
				unsigned char topBlock = getBlockAt(x, y + 1, z);
				unsigned char backBlock = getBlockAt(x, y, z - 1);
				unsigned char leftBlock = getBlockAt(x - 1, y, z);
				unsigned char rightBlock = getBlockAt(x + 1, y, z);

				if (frontChunkBlock == AIR)
					vertexData->push_back(Block::getFace(FRONT, x, y, z));
				if (bottomBlock == AIR)
					vertexData->push_back(Block::getFace(BOTTOM, x, y, z));
				if (leftBlock == AIR)
					vertexData->push_back(Block::getFace(LEFT, x, y, z));
				if (backBlock == AIR)
					vertexData->push_back(Block::getFace(BACK, x, y, z));
				if (topBlock == AIR)
					vertexData->push_back(Block::getFace(TOP, x, y, z));
				if (rightBlock == AIR)
					vertexData->push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}
	else
	{
		int z = 15;
		for (int x = 1; x < 15; x++)
		{
			for (int y = 1; y < 15; y++)
			{
				if (blocks[x][y][z] == AIR)
					continue;
				unsigned char bottomBlock = getBlockAt(x, y - 1, z);
				unsigned char topBlock = getBlockAt(x, y + 1, z);
				unsigned char backBlock = getBlockAt(x, y, z - 1);
				unsigned char leftBlock = getBlockAt(x - 1, y, z);
				unsigned char rightBlock = getBlockAt(x + 1, y, z);
				vertexData->push_back(Block::getFace(FRONT, x, y, z));

				if (bottomBlock == AIR)
					vertexData->push_back(Block::getFace(BOTTOM, x, y, z));
				if (backBlock == AIR)
					vertexData->push_back(Block::getFace(BACK, x, y, z));
				if (topBlock == AIR)
					vertexData->push_back(Block::getFace(TOP, x, y, z));
				if (leftBlock == AIR)
					vertexData->push_back(Block::getFace(LEFT, x, y, z));
				if (rightBlock == AIR)
					vertexData->push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}

	for (int x = 1; x < 15; x++)
	{
		for (int y = 1; y < 15; y++)
		{
			for (int z = 1; z < 15; z++)
			{
				if (blocks[x][y][z] == AIR)
					continue;
				int leftBlock = getBlockAt(x - 1, y, z);
				int rightBlock = getBlockAt(x + 1, y, z);
				int topBlock = getBlockAt(x, y + 1, z);
				int bottomBlock = getBlockAt(x, y-1, z);
				int backBlock = getBlockAt(x, y, z-1);
				int frontBlock = getBlockAt(x, y, z+1);

				if (leftBlock == AIR)
					vertexData->push_back(Block::getFace(LEFT, x, y, z));

				if (rightBlock == AIR)
					vertexData->push_back(Block::getFace(RIGHT, x, y, z));

				if (bottomBlock == AIR)
					vertexData->push_back(Block::getFace(BOTTOM, x, y, z));

				if (topBlock == AIR)
					vertexData->push_back(Block::getFace(TOP, x, y, z));

				if (backBlock == AIR)
					vertexData->push_back(Block::getFace(BACK, x, y, z));

				if (frontBlock == AIR)
					vertexData->push_back(Block::getFace(FRONT, x, y, z));

			}
		}
	}
}

ChunkMesh::ChunkMesh(Chunk* source, Chunk* top, Chunk* bottom, Chunk* left, Chunk* right, Chunk* front, Chunk* back)
{
	init(source, top, bottom, left, right, front, back);
}


void ChunkMesh::bind()
{
	vao.bind();
}
void ChunkMesh::unbind()
{
	vao.unbind();
}

void ChunkMesh::init(Chunk* source,Chunk* top, Chunk* bottom, Chunk* left, Chunk* right, Chunk* front, Chunk* back)
{
	vao = VAO();
	VertexFormat<unsigned int> format({ 1 });
	std::vector<unsigned int> data;
	getVertexData(data, source, top, bottom, left, right, front, back);
	renderedFaces = data.size();
	if (renderedFaces)
	{
		vbo = VBO<unsigned int>(data, format, true);
		vao.unbind();
		vbo.unbind();
	}
}

void ChunkMesh::getVertexData(std::vector<unsigned int>& result,Chunk* source, Chunk* top, Chunk* bottom, Chunk* left, Chunk* right, Chunk* front, Chunk* back)
{
	// bottom left back

	if (source->getBlockAt(0,0,0) != AIR)
	{
		if (!left || left->getBlockAt(15, 0, 0) == AIR)
			result.push_back(Block::getFace(LEFT, 0, 0, 0));
		if (!bottom || bottom->getBlockAt(0, 15, 0) == AIR)
			result.push_back(Block::getFace(BOTTOM, 0, 0, 0));
		if (!back || back->getBlockAt(0, 0, 15) == AIR)
			result.push_back(Block::getFace(BACK, 0, 0, 0));

		unsigned char topBlock = source->getBlockAt(0, 1, 0);
		unsigned char frontBlock = source->getBlockAt(0, 0, 1);
		unsigned char rightBlock = source->getBlockAt(1, 0, 0);
		if (topBlock == AIR)
			result.push_back(Block::getFace(TOP, 0, 0, 0));
		if (frontBlock == AIR)
			result.push_back(Block::getFace(FRONT, 0, 0, 0));
		if (rightBlock == AIR)
			result.push_back(Block::getFace(RIGHT, 0, 0, 0));
	}

	// bottom left front
	if (source->getBlockAt(0,0,15) != AIR)
	{
		if (!left || left->getBlockAt(15, 0, 15) == AIR)
			result.push_back(Block::getFace(LEFT, 0, 0, 15));
		if (!bottom || bottom->getBlockAt(0, 15, 15) == AIR)
			result.push_back(Block::getFace(BOTTOM, 0, 0, 15));
		if (!front || front->getBlockAt(0, 0, 0) == AIR)
			result.push_back(Block::getFace(FRONT, 0, 0, 15));

		unsigned char topBlock = source->getBlockAt(0, 1, 15);
		unsigned char backBlock = source->getBlockAt(0, 0, 14);
		unsigned char rightBlock = source->getBlockAt(1, 0, 15);
		if (topBlock == AIR)
			result.push_back(Block::getFace(TOP, 0, 0, 15));
		if (backBlock == AIR)
			result.push_back(Block::getFace(BACK, 0, 0, 15));
		if (rightBlock == AIR)
			result.push_back(Block::getFace(RIGHT, 0, 0, 15));
	}

	// top left back
	if (source->getBlockAt(0,15,0) != AIR)
	{
		if (!left || left->getBlockAt(15, 15, 0) == AIR)
			result.push_back(Block::getFace(LEFT, 0, 15, 0));
		if (!top || top->getBlockAt(0, 0, 0) == AIR)
			result.push_back(Block::getFace(TOP, 0, 15, 0));
		if (!back || back->getBlockAt(0, 15, 15) == AIR)
			result.push_back(Block::getFace(BACK, 0, 15, 0));

		unsigned char bottomBlock = source->getBlockAt(0, 14, 0);
		unsigned char frontBlock = source->getBlockAt(0, 15, 1);
		unsigned char rightBlock = source->getBlockAt(1, 15, 0);
		if (bottomBlock == AIR)
			result.push_back(Block::getFace(BOTTOM, 0, 15, 0));
		if (frontBlock == AIR)
			result.push_back(Block::getFace(FRONT, 0, 15, 0));
		if (rightBlock == AIR)
			result.push_back(Block::getFace(RIGHT, 0, 15, 0));
	}

	//top left front
	if (source->getBlockAt(0,15,15) != AIR)
	{
		if (!left || left->getBlockAt(15, 15, 15) == AIR)
			result.push_back(Block::getFace(LEFT, 0, 15, 15));
		if (!top || top->getBlockAt(0, 0, 15) == AIR)
			result.push_back(Block::getFace(TOP, 0, 15, 15));
		if (!front || front->getBlockAt(0, 15, 0) == AIR)
			result.push_back(Block::getFace(FRONT, 0, 15, 15));

		unsigned char bottomBlock = source->getBlockAt(0, 14, 15);
		unsigned char backBlock =   source->getBlockAt(0, 15, 14);
		unsigned char rightBlock =  source->getBlockAt(1, 15, 15);
		if (bottomBlock == AIR)
			result.push_back(Block::getFace(BOTTOM, 0, 15, 15));
		if (backBlock == AIR)
			result.push_back(Block::getFace(BACK, 0, 15, 15));
		if (rightBlock == AIR)
			result.push_back(Block::getFace(RIGHT, 0, 15, 15));
	}

	////////////////////////////////////////////////////

	// bottom RIGHT back

	if (source->getBlockAt(15, 0, 0) != AIR)
	{
		if (!right || right->getBlockAt(0, 0, 0) == AIR)
			result.push_back(Block::getFace(RIGHT, 15, 0, 0));
		if (!bottom || bottom->getBlockAt(15, 15, 0) == AIR)
			result.push_back(Block::getFace(BOTTOM, 15, 0, 0));
		if (!back || back->getBlockAt(15, 0, 15) == AIR)
			result.push_back(Block::getFace(BACK, 15, 0, 0));

		unsigned char topBlock =   source->getBlockAt(15, 1, 0);
		unsigned char frontBlock = source->getBlockAt(15, 0, 1);
		unsigned char leftBlock =  source->getBlockAt(14, 0, 0);
		if (topBlock == AIR)
			result.push_back(Block::getFace(TOP, 15, 0, 0));
		if (frontBlock == AIR)
			result.push_back(Block::getFace(FRONT, 15, 0, 0));
		if (leftBlock == AIR)
			result.push_back(Block::getFace(LEFT, 15, 0, 0));
	}

	// bottom RIGHT front
	if (source->getBlockAt(15, 0, 15) != AIR)
	{
		if (!right || right->getBlockAt(0, 0, 15) == AIR)
			result.push_back(Block::getFace(RIGHT, 15, 0, 15));
		if (!bottom || bottom->getBlockAt(15, 15, 15) == AIR)
			result.push_back(Block::getFace(BOTTOM, 15, 0, 15));
		if (!front || front->getBlockAt(15, 0, 0) == AIR)
			result.push_back(Block::getFace(FRONT, 15, 0, 15));

		unsigned char topBlock =  source->getBlockAt(15, 1, 15);
		unsigned char backBlock = source->getBlockAt(15, 0, 14);
		unsigned char leftBlock = source->getBlockAt(14, 0, 15);
		if (topBlock == AIR)
			result.push_back(Block::getFace(TOP, 15, 0, 15));
		if (backBlock == AIR)
			result.push_back(Block::getFace(BACK, 15, 0, 15));
		if (leftBlock == AIR)
			result.push_back(Block::getFace(LEFT, 15, 0, 15));
	}

	// top RIGHT back
	if (source->getBlockAt(15,15,0) != AIR)
	{
		if (!right || right->getBlockAt(0, 15, 0) == AIR)
			result.push_back(Block::getFace(RIGHT, 15, 15, 0));
		if (!top || top->getBlockAt(15, 0, 0) == AIR)
			result.push_back(Block::getFace(TOP, 15, 15, 0));
		if (!back || back->getBlockAt(15, 15, 15) == AIR)
			result.push_back(Block::getFace(BACK, 15, 15, 0));

		unsigned char bottomBlock = source->getBlockAt(15, 14, 0);
		unsigned char frontBlock =  source->getBlockAt(15, 15, 1);
		unsigned char leftBlock =   source->getBlockAt(14, 15, 0);
		if (bottomBlock == AIR)
			result.push_back(Block::getFace(BOTTOM, 15, 15, 0));
		if (frontBlock == AIR)
			result.push_back(Block::getFace(FRONT, 15, 15, 0));
		if (leftBlock == AIR)
			result.push_back(Block::getFace(LEFT, 15, 15, 0));
	}

	//top RIGHT front
	if (source->getBlockAt(15,15,15) != AIR)
	{
		if (!right || right->getBlockAt(0, 15, 15) == AIR)
			result.push_back(Block::getFace(RIGHT, 15, 15, 15));
		if (!top || top->getBlockAt(15, 0, 15) == AIR)
			result.push_back(Block::getFace(TOP, 15, 15, 15));
		if (!front || front->getBlockAt(15, 15, 0) == AIR)
			result.push_back(Block::getFace(FRONT, 15, 15, 15));

		unsigned char bottomBlock = source->getBlockAt(15, 14, 15);
		unsigned char backBlock =   source->getBlockAt(15, 15, 14);
		unsigned char leftBlock =   source->getBlockAt(14, 15, 15);
		if (bottomBlock == AIR)
			result.push_back(Block::getFace(BOTTOM, 15, 15, 15));
		if (backBlock == AIR)
			result.push_back(Block::getFace(BACK, 15, 15, 15));
		if (leftBlock == AIR)
			result.push_back(Block::getFace(LEFT, 15, 15, 15));
	}

	// THIS COULD BE DONE IN PARRALEL : TO DO: MULTIHREADING IN THE FUTURE !!!
	// ALL OF THIS !! CALCULATION FOR CORNERS // EDGES AND FOR EVERYTHING ELSE COULD BE DONE IN PARRALEL
	// THREADS FOR CORNERS, THREADS FOR EDGE STRIPS AND THREADS FOR INTERIOR OF THE CHUNK!!
	// MAYBE HUGE PERFORMANCE GAIN
	for (int z = 1; z < 15; z++)
	{
		// bottom left strip
		if (source->getBlockAt(0, 0, z) != AIR)
		{
			unsigned char topBlock =   source->getBlockAt(0, 1, z);
			unsigned char backBlock =  source->getBlockAt(0, 0, z - 1);
			unsigned char frontBlock = source->getBlockAt(0, 0, z + 1);
			unsigned char rightBlock = source->getBlockAt(1, 0, z);

			if (topBlock == AIR)
				result.push_back(Block::getFace(TOP, 0, 0, z));
			if (backBlock == AIR)
				result.push_back(Block::getFace(BACK, 0, 0, z));
			if (rightBlock == AIR)
				result.push_back(Block::getFace(RIGHT, 0, 0, z));
			if (frontBlock == AIR)
				result.push_back(Block::getFace(FRONT, 0, 0, z));
			if (!left || left->getBlockAt(15, 0, z) == AIR)
				result.push_back(Block::getFace(LEFT, 0, 0, z));
			if (!bottom || bottom->getBlockAt(0, 15, z) == AIR)
				result.push_back(Block::getFace(BOTTOM, 0, 0, z));

		}

		//bottom right strip
		if (source->getBlockAt(15, 0, z) != AIR)
		{
			unsigned char topBlock =   source->getBlockAt(15, 1, z);
			unsigned char backBlock =  source->getBlockAt(15, 0, z - 1);
			unsigned char frontBlock = source->getBlockAt(15, 0, z + 1);
			unsigned char leftBlock =  source->getBlockAt(14, 0, z);

			if (topBlock == AIR)
				result.push_back(Block::getFace(TOP, 15, 0, z));
			if (backBlock == AIR)
				result.push_back(Block::getFace(BACK, 15, 0, z));
			if (leftBlock == AIR)
				result.push_back(Block::getFace(LEFT, 15, 0, z));
			if (frontBlock == AIR)
				result.push_back(Block::getFace(FRONT, 15, 0, z));
			if (!right || right->getBlockAt(0, 0, z) == AIR)
				result.push_back(Block::getFace(RIGHT, 15, 0, z));
			if (!bottom || bottom->getBlockAt(15, 15, z) == AIR)
				result.push_back(Block::getFace(BOTTOM, 15, 0, z));
		}

		// top left strip
		if (source->getBlockAt(0,15,z) != AIR)
		{
			unsigned char bottomBlock = source->getBlockAt(0, 14, z);
			unsigned char backBlock =   source->getBlockAt(0, 15, z - 1);
			unsigned char frontBlock =  source->getBlockAt(0, 15, z + 1);
			unsigned char rightBlock =  source->getBlockAt(1, 15, z);

			if (bottomBlock == AIR)
				result.push_back(Block::getFace(BOTTOM, 0, 15, z));
			if (backBlock == AIR)
				result.push_back(Block::getFace(BACK, 0, 15, z));
			if (rightBlock == AIR)
				result.push_back(Block::getFace(RIGHT, 0, 15, z));
			if (frontBlock == AIR)
				result.push_back(Block::getFace(FRONT, 0, 15, z));
			if (!left || left->getBlockAt(15, 15, z) == AIR)
				result.push_back(Block::getFace(LEFT, 0, 15, z));
			if (!top || top->getBlockAt(0, 0, z) == AIR)
				result.push_back(Block::getFace(TOP, 0, 15, z));
		}

		//top right strip
		if (source->getBlockAt(15, 15, z) != AIR)
		{
			unsigned char bottomBlock = source->getBlockAt(15, 14, z);
			unsigned char backBlock =   source->getBlockAt(15, 15, z - 1);
			unsigned char frontBlock =  source->getBlockAt(15, 15, z + 1);
			unsigned char leftBlock =   source->getBlockAt(14, 15, z);

			if (bottomBlock == AIR)
				result.push_back(Block::getFace(BOTTOM, 15, 15, z));
			if (backBlock == AIR)
				result.push_back(Block::getFace(BACK, 15, 15, z));
			if (leftBlock == AIR)
				result.push_back(Block::getFace(LEFT, 15, 15, z));
			if (frontBlock == AIR)
				result.push_back(Block::getFace(FRONT, 15, 15, z));
			if (!right || right->getBlockAt(0, 15, z) == AIR)
				result.push_back(Block::getFace(RIGHT, 15, 15, z));
			if (!top || top->getBlockAt(15, 0, z) == AIR)
				result.push_back(Block::getFace(TOP, 15, 15, z));
		}
	}

	for (int x = 1; x < 15; x++)
	{
		// bottom back strip
		if (source->getBlockAt(x, 0, 0) != AIR)
		{
			unsigned char frontBlock = source->getBlockAt(x, 0, 1);
			unsigned char leftBlock =  source->getBlockAt(x - 1, 0, 0);
			unsigned char rightBlock = source->getBlockAt(x + 1, 0, 0);
			unsigned char topBlock =   source->getBlockAt(x, 1, 0);
			if (frontBlock == AIR)
				result.push_back(Block::getFace(FRONT, x, 0, 0));
			if (leftBlock == AIR)
				result.push_back(Block::getFace(LEFT, x, 0, 0));
			if (rightBlock == AIR)
				result.push_back(Block::getFace(RIGHT, x, 0, 0));
			if (topBlock == AIR)
				result.push_back(Block::getFace(TOP, x, 0, 0));
			if (!bottom || bottom->getBlockAt(x, 15, 0) == AIR)
				result.push_back(Block::getFace(BOTTOM, x, 0, 0));
			if (!back || back->getBlockAt(x, 0, 15) == AIR)
				result.push_back(Block::getFace(BACK, x, 0, 0));
		}
		// bottom front strip
		if (source->getBlockAt(x, 0, 15) != AIR)
		{
			unsigned char backBlock =  source->getBlockAt(x, 0, 14);
			unsigned char leftBlock =  source->getBlockAt(x - 1, 0, 15);
			unsigned char rightBlock = source->getBlockAt(x + 1, 0, 15);
			unsigned char topBlock =   source->getBlockAt(x, 1, 15);
			if (backBlock == AIR)
				result.push_back(Block::getFace(BACK, x, 0, 15));
			if (leftBlock == AIR)
				result.push_back(Block::getFace(LEFT, x, 0, 15));
			if (rightBlock == AIR)
				result.push_back(Block::getFace(RIGHT, x, 0, 15));
			if (topBlock == AIR)
				result.push_back(Block::getFace(TOP, x, 0, 15));
			if (!bottom || bottom->getBlockAt(x, 15, 15) == AIR)
				result.push_back(Block::getFace(BOTTOM, x, 0, 15));
			if (!front || front->getBlockAt(x, 0, 0) == AIR)
				result.push_back(Block::getFace(FRONT, x, 0, 15));
		}
		//top back strip
		if (source->getBlockAt(x,15,0) != AIR)
		{
			unsigned char frontBlock =  source->getBlockAt(x, 15, 1);
			unsigned char leftBlock =   source->getBlockAt(x - 1, 15, 0);
			unsigned char rightBlock =  source->getBlockAt(x + 1, 15, 0);
			unsigned char bottomBlock = source->getBlockAt(x, 14, 0);
			if (frontBlock == AIR)
				result.push_back(Block::getFace(FRONT, x, 15, 0));
			if (leftBlock == AIR)
				result.push_back(Block::getFace(LEFT, x, 15, 0));
			if (rightBlock == AIR)
				result.push_back(Block::getFace(RIGHT, x, 15, 0));
			if (bottomBlock == AIR)
				result.push_back(Block::getFace(BOTTOM, x, 15, 0));
			if (!top || top->getBlockAt(x, 0, 0) == AIR)
				result.push_back(Block::getFace(TOP, x, 15, 0));
			if (!back || back->getBlockAt(x, 15, 15) == AIR)
				result.push_back(Block::getFace(BACK, x, 15, 0));
		}
		// top front strip
		if (source->getBlockAt(x,15,15) != AIR)
		{
			unsigned char backBlock =   source->getBlockAt(x, 15, 14);
			unsigned char leftBlock =   source->getBlockAt(x - 1, 15, 15);
			unsigned char rightBlock =  source->getBlockAt(x + 1, 15, 15);
			unsigned char bottomBlock = source->getBlockAt(x, 14, 15);
			if (bottomBlock == AIR)
				result.push_back(Block::getFace(BOTTOM, x, 15, 15));
			if (leftBlock == AIR)
				result.push_back(Block::getFace(LEFT, x, 15, 15));
			if (rightBlock == AIR)
				result.push_back(Block::getFace(RIGHT, x, 15, 15));
			if (backBlock == AIR)
				result.push_back(Block::getFace(BACK, x, 15, 15));
			if (!top || top->getBlockAt(x, 0, 15) == AIR)
				result.push_back(Block::getFace(TOP, x, 15, 15));
			if (!front || front->getBlockAt(x, 15, 0) == AIR)
				result.push_back(Block::getFace(FRONT, x, 15, 15));
		}
	}

	for (int y = 1; y < 15; y++)
	{
		//left back strip
		if (source->getBlockAt(0, y, 0) != AIR)
		{
			unsigned char rightBlock =  source->getBlockAt(1, y, 0);
			unsigned char topBlock =    source->getBlockAt(0, y + 1, 0);
			unsigned char bottomBlock = source->getBlockAt(0, y - 1, 0);
			unsigned char frontBlock =  source->getBlockAt(0, y, 1);

			if (rightBlock == AIR)
				result.push_back(Block::getFace(RIGHT, 0, y, 0));
			if (topBlock == AIR)
				result.push_back(Block::getFace(TOP, 0, y, 0));
			if (bottomBlock == AIR)
				result.push_back(Block::getFace(BOTTOM, 0, y, 0));
			if (frontBlock == AIR)
				result.push_back(Block::getFace(FRONT, 0, y, 0));
			if (!left || left->getBlockAt(15, y, 0) == AIR)
				result.push_back(Block::getFace(LEFT, 0, y, 0));
			if (!back || back->getBlockAt(0, y, 15) == AIR)
				result.push_back(Block::getFace(BACK, 0, y, 0));
		}
		//right back strip
		if (source->getBlockAt(15,y,0) != AIR)
		{
			unsigned char leftBlock =   source->getBlockAt(14, y, 0);
			unsigned char topBlock =    source->getBlockAt(15, y + 1, 0);
			unsigned char bottomBlock = source->getBlockAt(15, y - 1, 0);
			unsigned char frontBlock =  source->getBlockAt(15, y, 1);

			if (leftBlock == AIR)
				result.push_back(Block::getFace(LEFT, 15, y, 0));
			if (topBlock == AIR)
				result.push_back(Block::getFace(TOP, 15, y, 0));
			if (bottomBlock == AIR)
				result.push_back(Block::getFace(BOTTOM, 15, y, 0));
			if (frontBlock == AIR)
				result.push_back(Block::getFace(FRONT, 15, y, 0));
			if (!right || right->getBlockAt(0, y, 0) == AIR)
				result.push_back(Block::getFace(RIGHT, 15, y, 0));
			if (!back || back->getBlockAt(15, y, 15) == AIR)
				result.push_back(Block::getFace(BACK, 15, y, 0));
		}
		//left front strip
		if (source->getBlockAt(0,y,15) != AIR)
		{
			unsigned char rightBlock =  source->getBlockAt(1, y, 15);
			unsigned char topBlock =    source->getBlockAt(0, y + 1, 15);
			unsigned char bottomBlock = source->getBlockAt(0, y - 1, 15);
			unsigned char backBlock =   source->getBlockAt(0, y, 14);

			if (rightBlock == AIR)
				result.push_back(Block::getFace(RIGHT, 0, y, 15));
			if (topBlock == AIR)
				result.push_back(Block::getFace(TOP, 0, y, 15));
			if (bottomBlock == AIR)
				result.push_back(Block::getFace(BOTTOM, 0, y, 15));
			if (backBlock == AIR)
				result.push_back(Block::getFace(BACK, 0, y, 15));
			if (!left || left->getBlockAt(15, y, 15) == AIR)
				result.push_back(Block::getFace(LEFT, 0, y, 15));
			if (!front || front->getBlockAt(0, y, 0) == AIR)
				result.push_back(Block::getFace(FRONT, 0, y, 15));
		}
		//right front strip
		if (source->getBlockAt(15,y,15) != AIR)
		{
			unsigned char leftBlock =   source->getBlockAt(14, y, 15);
			unsigned char topBlock =    source->getBlockAt(15, y + 1, 15);
			unsigned char bottomBlock = source->getBlockAt(15, y - 1, 15);
			unsigned char backBlock =   source->getBlockAt(15, y, 14);

			if (leftBlock == AIR)
				result.push_back(Block::getFace(LEFT, 15, y, 15));
			if (topBlock == AIR)
				result.push_back(Block::getFace(TOP, 15, y, 15));
			if (bottomBlock == AIR)
				result.push_back(Block::getFace(BOTTOM, 15, y, 15));
			if (backBlock == AIR)
				result.push_back(Block::getFace(BACK, 15, y, 15));
			if (!right || right->getBlockAt(0, y, 15) == AIR)
				result.push_back(Block::getFace(RIGHT, 15, y, 15));
			if (!front || front->getBlockAt(15, y, 0) == AIR)
				result.push_back(Block::getFace(FRONT, 15, y, 15));
		}
	}

	//faces
	if (left)
	{
		int x = 0;
		for (int z = 1; z < 15; z++)
		{
			for (int y = 1; y < 15; y++)
			{
				unsigned char currChunkBlock = source->getBlockAt(x,y,z);
				if (currChunkBlock == AIR)
					continue;
				unsigned char leftChunkBlock = left->getBlockAt(15 - x, y, z);

				unsigned char topBlock =    source->getBlockAt(x, y + 1, z);
				unsigned char bottomBlock = source->getBlockAt(x, y - 1, z);
				unsigned char frontBlock =  source->getBlockAt(x, y, z + 1);
				unsigned char backBlock =   source->getBlockAt(x, y, z - 1);
				unsigned char rightBlock =  source->getBlockAt(x + 1, y, z);

				if (leftChunkBlock == AIR)
					result.push_back(Block::getFace(LEFT, x, y, z));
				if (topBlock == AIR)
					result.push_back(Block::getFace(TOP, x, y, z));
				if (bottomBlock == AIR)
					result.push_back(Block::getFace(BOTTOM, x, y, z));
				if (frontBlock == AIR)
					result.push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					result.push_back(Block::getFace(BACK, x, y, z));
				if (rightBlock == AIR)
					result.push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}
	else
	{
		int x = 0;
		for (int z = 1; z < 15; z++)
		{
			for (int y = 1; y < 15; y++)
			{
				if (source->getBlockAt(x,y,z) == AIR)
					continue;
				unsigned char topBlock =    source->getBlockAt(x, y + 1, z);
				unsigned char bottomBlock = source->getBlockAt(x, y - 1, z);
				unsigned char frontBlock =  source->getBlockAt(x, y, z + 1);
				unsigned char backBlock =   source->getBlockAt(x, y, z - 1);
				unsigned char rightBlock =  source->getBlockAt(x + 1, y, z);
				result.push_back(Block::getFace(LEFT, x, y, z));

				if (topBlock == AIR)
					result.push_back(Block::getFace(TOP, x, y, z));
				if (bottomBlock == AIR)
					result.push_back(Block::getFace(BOTTOM, x, y, z));
				if (frontBlock == AIR)
					result.push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					result.push_back(Block::getFace(BACK, x, y, z));
				if (rightBlock == AIR)
					result.push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}

	if (right)
	{
		int x = 15;
		for (int z = 1; z < 15; z++)
		{
			for (int y = 1; y < 15; y++)
			{
				unsigned char currChunkBlock = source->getBlockAt(x,y,z);
				if (currChunkBlock == AIR)
					continue;
				unsigned char rightChunkBlock = right->getBlockAt(15 - x, y, z);

				unsigned char topBlock =    source->getBlockAt(x, y + 1, z);
				unsigned char bottomBlock = source->getBlockAt(x, y - 1, z);
				unsigned char frontBlock =  source->getBlockAt(x, y, z + 1);
				unsigned char backBlock =   source->getBlockAt(x, y, z - 1);
				unsigned char leftBlock =   source->getBlockAt(x - 1, y, z);

				if (rightChunkBlock == AIR)
					result.push_back(Block::getFace(RIGHT, x, y, z));
				if (topBlock == AIR)
					result.push_back(Block::getFace(TOP, x, y, z));
				if (bottomBlock == AIR)
					result.push_back(Block::getFace(BOTTOM, x, y, z));
				if (frontBlock == AIR)
					result.push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					result.push_back(Block::getFace(BACK, x, y, z));
				if (leftBlock == AIR)
					result.push_back(Block::getFace(LEFT, x, y, z));
			}
		}
	}
	else
	{
		int x = 15;
		for (int z = 1; z < 15; z++)
		{
			for (int y = 1; y < 15; y++)
			{
				if (source->getBlockAt(x,y,z) == AIR)
					continue;
				unsigned char topBlock =    source->getBlockAt(x, y + 1, z);
				unsigned char bottomBlock = source->getBlockAt(x, y - 1, z);
				unsigned char frontBlock =  source->getBlockAt(x, y, z + 1);
				unsigned char backBlock =   source->getBlockAt(x, y, z - 1);
				unsigned char leftBlock =   source->getBlockAt(x - 1, y, z);
				result.push_back(Block::getFace(RIGHT, x, y, z));

				if (topBlock == AIR)
					result.push_back(Block::getFace(TOP, x, y, z));
				if (bottomBlock == AIR)
					result.push_back(Block::getFace(BOTTOM, x, y, z));
				if (frontBlock == AIR)
					result.push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					result.push_back(Block::getFace(BACK, x, y, z));
				if (leftBlock == AIR)
					result.push_back(Block::getFace(LEFT, x, y, z));
			}
		}
	}

	if (bottom)
	{
		int y = 0;
		for (int x = 1; x < 15; x++)
		{
			for (int z = 1; z < 15; z++)
			{
				unsigned char currChunkBlock = source->getBlockAt(x,y,z);
				if (currChunkBlock == AIR)
					continue;
				unsigned char bottomChunkBlock = bottom->getBlockAt(x, 15 - y, z);

				unsigned char topBlock =   source->getBlockAt(x, y + 1, z);
				unsigned char frontBlock = source->getBlockAt(x, y, z + 1);
				unsigned char backBlock =  source->getBlockAt(x, y, z - 1);
				unsigned char leftBlock =  source->getBlockAt(x - 1, y, z);
				unsigned char rightBlock = source->getBlockAt(x + 1, y, z);

				if (bottomChunkBlock == AIR)
					result.push_back(Block::getFace(BOTTOM, x, y, z));
				if (topBlock == AIR)
					result.push_back(Block::getFace(TOP, x, y, z));
				if (leftBlock == AIR)
					result.push_back(Block::getFace(LEFT, x, y, z));
				if (frontBlock == AIR)
					result.push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					result.push_back(Block::getFace(BACK, x, y, z));
				if (rightBlock == AIR)
					result.push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}
	else
	{
		int y = 0;
		for (int x = 1; x < 15; x++)
		{
			for (int z = 1; z < 15; z++)
			{
				if (source->getBlockAt(x,y,z) == AIR)
					continue;
				unsigned char topBlock =   source->getBlockAt(x, y + 1, z);
				unsigned char frontBlock = source->getBlockAt(x, y, z + 1);
				unsigned char backBlock =  source->getBlockAt(x, y, z - 1);
				unsigned char leftBlock =  source->getBlockAt(x - 1, y, z);
				unsigned char rightBlock = source->getBlockAt(x + 1, y, z);
				result.push_back(Block::getFace(BOTTOM, x, y, z));

				if (topBlock == AIR)
					result.push_back(Block::getFace(TOP, x, y, z));
				if (frontBlock == AIR)
					result.push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					result.push_back(Block::getFace(BACK, x, y, z));
				if (leftBlock == AIR)
					result.push_back(Block::getFace(LEFT, x, y, z));
				if (rightBlock == AIR)
					result.push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}

	if (top)
	{
		int y = 15;
		for (int x = 1; x < 15; x++)
		{
			for (int z = 1; z < 15; z++)
			{
				unsigned char currChunkBlock = source->getBlockAt(x,y,z);
				if (currChunkBlock == AIR)
					continue;
				unsigned char topChunkBlock = top->getBlockAt(x, 15 - y, z);

				unsigned char bottomBlock = source->getBlockAt(x, y - 1, z);
				unsigned char frontBlock =  source->getBlockAt(x, y, z + 1);
				unsigned char backBlock =   source->getBlockAt(x, y, z - 1);
				unsigned char leftBlock =   source->getBlockAt(x - 1, y, z);
				unsigned char rightBlock =  source->getBlockAt(x + 1, y, z);

				if (topChunkBlock == AIR)
					result.push_back(Block::getFace(TOP, x, y, z));
				if (bottomBlock == AIR)
					result.push_back(Block::getFace(BOTTOM, x, y, z));
				if (leftBlock == AIR)
					result.push_back(Block::getFace(LEFT, x, y, z));
				if (frontBlock == AIR)
					result.push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					result.push_back(Block::getFace(BACK, x, y, z));
				if (rightBlock == AIR)
					result.push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}
	else
	{
		int y = 15;
		for (int x = 1; x < 15; x++)
		{
			for (int z = 1; z < 15; z++)
			{
				if (source->getBlockAt(x,y,z) == AIR)
					continue;
				unsigned char bottomBlock = source->getBlockAt(x, y - 1, z);
				unsigned char frontBlock =  source->getBlockAt(x, y, z + 1);
				unsigned char backBlock =   source->getBlockAt(x, y, z - 1);
				unsigned char leftBlock =   source->getBlockAt(x - 1, y, z);
				unsigned char rightBlock =  source->getBlockAt(x + 1, y, z);
				result.push_back(Block::getFace(TOP, x, y, z));

				if (bottomBlock == AIR)
					result.push_back(Block::getFace(BOTTOM, x, y, z));
				if (frontBlock == AIR)
					result.push_back(Block::getFace(FRONT, x, y, z));
				if (backBlock == AIR)
					result.push_back(Block::getFace(BACK, x, y, z));
				if (leftBlock == AIR)
					result.push_back(Block::getFace(LEFT, x, y, z));
				if (rightBlock == AIR)
					result.push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}

	if (back)
	{
		int z = 0;
		for (int x = 1; x < 15; x++)
		{
			for (int y = 1; y < 15; y++)
			{
				unsigned char currChunkBlock = source->getBlockAt(x,y,z);
				if (currChunkBlock == AIR)
					continue;
				unsigned char backChunkBlock = back->getBlockAt(x, y, 15 - z);

				unsigned char bottomBlock = source->getBlockAt(x, y - 1, z);
				unsigned char topBlock =    source->getBlockAt(x, y + 1, z);
				unsigned char frontBlock =  source->getBlockAt(x, y, z + 1);
				unsigned char leftBlock =   source->getBlockAt(x - 1, y, z);
				unsigned char rightBlock =  source->getBlockAt(x + 1, y, z);

				if (backChunkBlock == AIR)
					result.push_back(Block::getFace(BACK, x, y, z));
				if (bottomBlock == AIR)
					result.push_back(Block::getFace(BOTTOM, x, y, z));
				if (leftBlock == AIR)
					result.push_back(Block::getFace(LEFT, x, y, z));
				if (frontBlock == AIR)
					result.push_back(Block::getFace(FRONT, x, y, z));
				if (topBlock == AIR)
					result.push_back(Block::getFace(TOP, x, y, z));
				if (rightBlock == AIR)
					result.push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}
	else
	{
		int z = 0;
		for (int x = 1; x < 15; x++)
		{
			for (int y = 1; y < 15; y++)
			{
				if (source->getBlockAt(x,y,z) == AIR)
					continue;
				unsigned char bottomBlock = source->getBlockAt(x, y - 1, z);
				unsigned char topBlock =    source->getBlockAt(x, y + 1, z);
				unsigned char frontBlock =  source->getBlockAt(x, y, z + 1);
				unsigned char leftBlock =   source->getBlockAt(x - 1, y, z);
				unsigned char rightBlock =  source->getBlockAt(x + 1, y, z);
				result.push_back(Block::getFace(BACK, x, y, z));

				if (bottomBlock == AIR)
					result.push_back(Block::getFace(BOTTOM, x, y, z));
				if (frontBlock == AIR)
					result.push_back(Block::getFace(FRONT, x, y, z));
				if (topBlock == AIR)
					result.push_back(Block::getFace(TOP, x, y, z));
				if (leftBlock == AIR)
					result.push_back(Block::getFace(LEFT, x, y, z));
				if (rightBlock == AIR)
					result.push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}

	if (front)
	{
		int z = 15;
		for (int x = 1; x < 15; x++)
		{
			for (int y = 1; y < 15; y++)
			{
				unsigned char currChunkBlock = source->getBlockAt(x,y,z);
				if (currChunkBlock == AIR)
					continue;
				unsigned char frontChunkBlock = front->getBlockAt(x, y, 15 - z);

				unsigned char bottomBlock = source->getBlockAt(x, y - 1, z);
				unsigned char topBlock =    source->getBlockAt(x, y + 1, z);
				unsigned char backBlock =   source->getBlockAt(x, y, z - 1);
				unsigned char leftBlock =   source->getBlockAt(x - 1, y, z);
				unsigned char rightBlock =  source->getBlockAt(x + 1, y, z);

				if (frontChunkBlock == AIR)
					result.push_back(Block::getFace(FRONT, x, y, z));
				if (bottomBlock == AIR)
					result.push_back(Block::getFace(BOTTOM, x, y, z));
				if (leftBlock == AIR)
					result.push_back(Block::getFace(LEFT, x, y, z));
				if (backBlock == AIR)
					result.push_back(Block::getFace(BACK, x, y, z));
				if (topBlock == AIR)
					result.push_back(Block::getFace(TOP, x, y, z));
				if (rightBlock == AIR)
					result.push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}
	else
	{
		int z = 15;
		for (int x = 1; x < 15; x++)
		{
			for (int y = 1; y < 15; y++)
			{
				if (source->getBlockAt(x,y,z) == AIR)
					continue;
				unsigned char bottomBlock = source->getBlockAt(x, y - 1, z);
				unsigned char topBlock =    source->getBlockAt(x, y + 1, z);
				unsigned char backBlock =   source->getBlockAt(x, y, z - 1);
				unsigned char leftBlock =   source->getBlockAt(x - 1, y, z);
				unsigned char rightBlock =  source->getBlockAt(x + 1, y, z);
				result.push_back(Block::getFace(FRONT, x, y, z));

				if (bottomBlock == AIR)
					result.push_back(Block::getFace(BOTTOM, x, y, z));
				if (backBlock == AIR)
					result.push_back(Block::getFace(BACK, x, y, z));
				if (topBlock == AIR)
					result.push_back(Block::getFace(TOP, x, y, z));
				if (leftBlock == AIR)
					result.push_back(Block::getFace(LEFT, x, y, z));
				if (rightBlock == AIR)
					result.push_back(Block::getFace(RIGHT, x, y, z));
			}
		}
	}

	for (int x = 1; x < 15; x++)
	{
		for (int y = 1; y < 15; y++)
		{
			for (int z = 1; z < 15; z++)
			{
				if (source->getBlockAt(x,y,z) == AIR)
					continue;
				int leftBlock =   source->getBlockAt(x - 1, y, z);
				int rightBlock =  source->getBlockAt(x + 1, y, z);
				int topBlock =    source->getBlockAt(x, y + 1, z);
				int bottomBlock = source->getBlockAt(x, y - 1, z);
				int backBlock =   source->getBlockAt(x, y, z - 1);
				int frontBlock =  source->getBlockAt(x, y, z + 1);

				if (leftBlock == AIR)
					result.push_back(Block::getFace(LEFT, x, y, z));

				if (rightBlock == AIR)
					result.push_back(Block::getFace(RIGHT, x, y, z));

				if (bottomBlock == AIR)
					result.push_back(Block::getFace(BOTTOM, x, y, z));

				if (topBlock == AIR)
					result.push_back(Block::getFace(TOP, x, y, z));

				if (backBlock == AIR)
					result.push_back(Block::getFace(BACK, x, y, z));

				if (frontBlock == AIR)
					result.push_back(Block::getFace(FRONT, x, y, z));

			}
		}
	}
}