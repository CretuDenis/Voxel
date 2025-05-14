#pragma once
#include <glm/glm.hpp>
#include "FastNoiseLite.h"
#include "VBO.h"
#include "VAO.h"
#include "Shader.h"

constexpr int32_t chunk_width = 16;
constexpr int32_t chunk_depth = 16;
constexpr int32_t column_height = 32 * 16; // in chunks
constexpr int32_t chunk_height = column_height * chunk_width;
constexpr int32_t total_blocks = column_height * chunk_width * chunk_depth;
constexpr int32_t sea_level = 175;
constexpr int32_t height_offset = 100;
constexpr int32_t stone_threshold = 300;

constexpr int32_t max_loaded_chunks = 100;

struct loaded_chunks
{
	std::vector<glm::ivec2> positions{};
	std::vector<VAO> vaos{};
	std::vector<uint32_t> rendered_faces{};
};

enum block_type : uint8_t {
	AIR_BLOCK,
	DIRT_BLOCK,
	STONE_BLOCK,
	GRASS_BLOCK,
	WATER_BLOCK
};

enum face_type : uint8_t {
	LEFT_FACE,
	RIGHT_FACE,
	FRONT_FACE,
	BACK_FACE,
	TOP_FACE,
	BOTTOM_FACE
};

enum texture_type : uint8_t {
	DIRT_TEXTURE,
	FULL_GRASS_TEXTURE,
	GRASS_SIDE_TEXTURE,
	STONE_TEXTURE,
	WATER_TEXTURE
};

struct chunks_data
{
	std::vector<VAO> vaos{};
	std::vector<uint32_t> rendered_faces{};
};

constexpr uint8_t power_factor = 2;
constexpr uint8_t division_factor = 10;
constexpr uint8_t max_height = 200;

constexpr inline glm::uvec3 map_index_3d(const int& index)
{
	return { index / (column_height * chunk_depth), (index % (column_height * chunk_depth)) % column_height, (index % (column_height * chunk_depth)) / column_height };
}

constexpr inline uint32_t map_3d_index(const glm::ivec3& pos)
{
	return pos.x * (column_height * chunk_depth) + pos.z * column_height + pos.y;
}

void generate_chunk_column(const glm::ivec2& chunk_position, uint8_t chunk_block_buffer[column_height * chunk_width * chunk_depth],FastNoiseLite& noise)
{
	int beginX = chunk_position.x * chunk_width;
	int beginZ = chunk_position.y * chunk_depth;

	int count = 0;
	for (int noiseX = beginX; noiseX <= beginX + chunk_width-1; noiseX++)
	{
		for (int noiseZ = beginZ; noiseZ <= beginZ + chunk_depth - 1; noiseZ++)
		{
			float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(noiseX) / division_factor, static_cast<float>(noiseZ) / division_factor);
			int noise_height = std::pow((1.0 - noiseGotNoiseValue), power_factor) * max_height + height_offset;
			int current_height = column_height-1;
			while (current_height)
			{
				int index = map_3d_index(glm::ivec3(chunk_position.x < 0 ? noiseX-beginX : noiseX % chunk_width, current_height, chunk_position.y < 0 ? noiseZ-beginZ : noiseZ % chunk_depth));
				if (current_height < sea_level && chunk_block_buffer[index] == block_type::AIR_BLOCK)
					chunk_block_buffer[index] = block_type::WATER_BLOCK;
				else if(current_height <= noise_height && current_height >= stone_threshold)
					chunk_block_buffer[index] = block_type::STONE_BLOCK;
				else if(current_height <= noise_height)
					chunk_block_buffer[index] = block_type::DIRT_BLOCK;
				current_height--;
			}
		}
	}
}

constexpr glm::ivec2 local_to_world_coord(const glm::ivec2& in_chunk_offset, const glm::ivec3& chunk_offset)
{
	int beginX = chunk_offset.x < 0 ? chunk_offset.x * chunk_width + 1 : chunk_offset.x * chunk_width;
	int beginZ = chunk_offset.y < 0 ? chunk_offset.y * chunk_depth + 1 : chunk_offset.y * chunk_depth;
	return glm::ivec2(beginX + in_chunk_offset.x, beginZ + in_chunk_offset.y);
}

constexpr inline uint8_t get_block(uint8_t block_buffer[total_blocks],const glm::ivec2& chunk_pos, const glm::ivec3& in_chunk_offset,FastNoiseLite& noise)
{
	// generate the column in the back chunk
	if (in_chunk_offset.z < 0)
	{
		int beginX = chunk_pos.x * chunk_width;
		int beginZ = chunk_pos.y * chunk_depth;

		float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(beginX + in_chunk_offset.x) / division_factor, static_cast<float>(beginZ - 1) / division_factor);
		int noiseHeight = std::pow((1.0 - noiseGotNoiseValue), power_factor) * max_height + height_offset;
		if (noiseHeight >= in_chunk_offset.y)
			return block_type::DIRT_BLOCK;
		return block_type::AIR_BLOCK;
	}
	
	// generate the column in the front chunk
	if (in_chunk_offset.z > 15)
	{
		int beginX = chunk_pos.x * chunk_width;
		int beginZ = chunk_pos.y * chunk_depth;

		float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(beginX + in_chunk_offset.x) / division_factor, static_cast<float>(beginZ + chunk_depth) / division_factor);
		int noiseHeight = std::pow((1.0 - noiseGotNoiseValue), power_factor) * max_height + height_offset;
		if (noiseHeight >= in_chunk_offset.y)
			return block_type::DIRT_BLOCK;
		return block_type::AIR_BLOCK;

	}

	if (in_chunk_offset.x < 0)
	{
		int beginX = chunk_pos.x * chunk_width;
		int beginZ = chunk_pos.y * chunk_depth;

		float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(beginX - 1) / division_factor, static_cast<float>(beginZ + in_chunk_offset.z) / division_factor);
		int noiseHeight = std::pow((1.0 - noiseGotNoiseValue), power_factor) * max_height + height_offset;
		if (noiseHeight >= in_chunk_offset.y)
			return block_type::DIRT_BLOCK;
		return block_type::AIR_BLOCK;
	}

	if (in_chunk_offset.x > 15)
	{
		int beginX = chunk_pos.x * chunk_width;
		int beginZ = chunk_pos.y * chunk_depth;

		float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(beginX + chunk_width) / division_factor, static_cast<float>(beginZ + in_chunk_offset.z) / division_factor);
		int noiseHeight = std::pow((1.0 - noiseGotNoiseValue), power_factor) * max_height + height_offset;
		if (noiseHeight >= in_chunk_offset.y)
			return block_type::DIRT_BLOCK;
		return block_type::AIR_BLOCK;
	}

	if (in_chunk_offset.y <= 0)
		return block_type::DIRT_BLOCK;

	if (in_chunk_offset.y > 511)
		return block_type::AIR_BLOCK;
	return block_buffer[map_3d_index(in_chunk_offset)];
}

uint32_t compress_face(const uint8_t& texture_index,face_type face, const glm::uvec3& pos)//,const uint32_t& x,const uint32_t& y,const uint32_t& z)
{
	uint32_t compressed_face = 0x00000000;
	compressed_face |= pos.x | pos.y << 4 | pos.z << 13;
	compressed_face |= face << 17;
	compressed_face |= texture_index << 20;
	return compressed_face;
}

uint32_t generate_chunk_mesh(const glm::ivec2& in_world_chunk_offset, uint8_t chunk_block_buffer[total_blocks], std::vector<VAO>& vaoObjectBuffer,FastNoiseLite& noise)
{
	std::vector<uint32_t> compressed_face_buffer;
	for (int i = 0; i < total_blocks; i++)
	{
		if (chunk_block_buffer[i] == block_type::AIR_BLOCK)
			continue;

		glm::ivec3 in_chunk_pos = map_index_3d(i);
		uint8_t current_block = chunk_block_buffer[i];

		uint8_t left_block = get_block(chunk_block_buffer, in_world_chunk_offset, in_chunk_pos - glm::ivec3(1, 0, 0),noise);
		uint8_t right_block = get_block(chunk_block_buffer, in_world_chunk_offset, in_chunk_pos + glm::ivec3(1, 0, 0), noise);
		uint8_t top_block = get_block(chunk_block_buffer, in_world_chunk_offset, in_chunk_pos + glm::ivec3(0, 1, 0), noise);
		uint8_t bottom_block = get_block(chunk_block_buffer, in_world_chunk_offset, in_chunk_pos - glm::ivec3(0, 1, 0), noise);
		uint8_t front_block = get_block(chunk_block_buffer, in_world_chunk_offset, in_chunk_pos + glm::ivec3(0, 0, 1), noise);
		uint8_t back_block = get_block(chunk_block_buffer, in_world_chunk_offset, in_chunk_pos - glm::ivec3(0, 0, 1), noise);

		switch (current_block)
		{
		case block_type::DIRT_BLOCK:
			if(left_block == block_type::AIR_BLOCK)
				compressed_face_buffer.push_back(compress_face(texture_type::GRASS_SIDE_TEXTURE,face_type::LEFT_FACE, in_chunk_pos));
			if (right_block == block_type::AIR_BLOCK)
				compressed_face_buffer.push_back(compress_face(texture_type::GRASS_SIDE_TEXTURE, face_type::RIGHT_FACE, in_chunk_pos));
			if (top_block == block_type::AIR_BLOCK)
				compressed_face_buffer.push_back(compress_face(texture_type::FULL_GRASS_TEXTURE,face_type::TOP_FACE, in_chunk_pos));
			if (bottom_block == block_type::AIR_BLOCK)
				compressed_face_buffer.push_back(compress_face(texture_type::DIRT_TEXTURE,face_type::BOTTOM_FACE, in_chunk_pos));
			if (front_block == block_type::AIR_BLOCK)
				compressed_face_buffer.push_back(compress_face(texture_type::GRASS_SIDE_TEXTURE,face_type::FRONT_FACE, in_chunk_pos));
			if (back_block == block_type::AIR_BLOCK)
				compressed_face_buffer.push_back(compress_face(texture_type::GRASS_SIDE_TEXTURE,face_type::BACK_FACE, in_chunk_pos));
			break;
		case block_type::WATER_BLOCK:
			if (top_block == block_type::AIR_BLOCK)
				compressed_face_buffer.push_back(compress_face(texture_type::WATER_TEXTURE, face_type::TOP_FACE, in_chunk_pos));
			break;
		case block_type::STONE_BLOCK:
			if (left_block == block_type::AIR_BLOCK)
				compressed_face_buffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::LEFT_FACE, in_chunk_pos));
			if (right_block == block_type::AIR_BLOCK)
				compressed_face_buffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::RIGHT_FACE, in_chunk_pos));
			if (top_block == block_type::AIR_BLOCK)
				compressed_face_buffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::TOP_FACE, in_chunk_pos));
			if (bottom_block == block_type::AIR_BLOCK)
				compressed_face_buffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::BOTTOM_FACE, in_chunk_pos));
			if (front_block == block_type::AIR_BLOCK)
				compressed_face_buffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::FRONT_FACE, in_chunk_pos));
			if (back_block == block_type::AIR_BLOCK)
				compressed_face_buffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::BACK_FACE, in_chunk_pos));
			break;
		default:
			break;
		}
	}

	VertexFormat<uint32_t> format({ 1 });
	VAO vao = VAO();
	VBO<uint32_t> vbo(compressed_face_buffer, format, true);
	vao.unbind();
	vbo.unbind();
	vaoObjectBuffer.push_back(vao);
	return compressed_face_buffer.size();
}

void draw_chunk_mesh(Shader& shader,VAO& vao,const glm::vec3& chunk_offset,uint32_t rendered_faces)
{
	shader.setUniformVec3("chunkOffset", chunk_offset);
	vao.bind();
	glDrawArraysInstanced(GL_TRIANGLES, 0, 6, rendered_faces);
	vao.unbind();
}