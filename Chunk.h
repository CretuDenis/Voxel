#pragma once

#include <vector>
#include <glm/glm.hpp>
#include "Block.h"
#include "VAO.h"
#include "VBO.h"
#include "FastNoiseLite.h"
#include "stdint.h"
#include "World.h"
#include <chrono>
#include <iostream>

#define AIR 0x00
#define DIRT 0x01
#define GRASS 0x02
#define STONE 0x03

#define LEFT_CULLED 0x01
#define RIGHT_CULLED 0x02
#define TOP_CULLED 0x04
#define BOTTOM_CULLED 0x08
#define FRONT_CULLED 0x10
#define BACK_CULLED 0x20

#define MAP_3D_1D(x,y,z) x + c_ChunkWidth * (y + c_ChunkHeight * z)
#define MAP_2D_1D(row,col,width) width * row + col

constexpr uint32_t c_ChunkWidth = 16;
constexpr uint32_t c_ChunkHeight = 16;
constexpr uint32_t c_ChunkDepth = 16;
constexpr uint32_t c_MaxChunks = 20;
constexpr uint32_t c_MaxFaces = c_ChunkWidth * c_ChunkHeight * c_ChunkDepth / 8;


class Chunk : Renderable
{
private:
	unsigned char blocks[16][16][16]; 
	unsigned int renderedFaces;
	glm::vec3 chunkPos;
	VAO m_chunkVAO;
	VBO<unsigned int> m_chunkVBO;
	std::vector<unsigned int>* vertexData;
public:
	bool initialized;
public:
	Chunk();
	Chunk(const glm::vec3& pos);
	Chunk(FastNoiseLite& noise, const glm::vec3& worldPos);
	Chunk(const glm::vec3& pos, int full);
	~Chunk();
	void init();

	unsigned char getBlockAt(const unsigned int& x, const unsigned int& y, const unsigned int& z);
	glm::vec3 getChunkPos() { return chunkPos; }
	std::vector<unsigned int>* getVertexData() { return vertexData; }

	void cullFaces(Chunk* left, Chunk* right, Chunk* top, Chunk* bottom, Chunk* front, Chunk* back);
	void bind() { m_chunkVAO.bind(); m_chunkVBO.bind(); }
	void unbind() { m_chunkVAO.unbind(); m_chunkVBO.unbind(); }
	void setBlock(const glm::vec3& pos, const unsigned char& block);
	void setChunkPos(const glm::vec3& pos) { chunkPos = pos; }
	inline unsigned int getRenderedFaces() { return renderedFaces; }

	void increaseX() { chunkPos = glm::vec3(chunkPos.x + 1, chunkPos.y, chunkPos.z); }
	void decreaseX() { chunkPos = glm::vec3(chunkPos.x - 1, chunkPos.y, chunkPos.z); }
};

class ChunkMesh : Renderable
{
public:
	unsigned int renderedFaces;
	ChunkMesh(Chunk* source, Chunk* top, Chunk* bottom, Chunk* left, Chunk* right, Chunk* front, Chunk* back);

	void bind();
	void unbind();
private:
	VAO vao;
	VBO<unsigned int> vbo;
private:
	void init(Chunk* source,Chunk* top, Chunk* bottom, Chunk* left, Chunk* right, Chunk* front, Chunk* back);
	void getVertexData(std::vector<unsigned int>& result,Chunk* source,Chunk* top, Chunk* bottom, Chunk* left, Chunk* right, Chunk* front, Chunk* back);

};