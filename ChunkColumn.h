#pragma once
#include <glm/glm.hpp>
#include "FastNoiseLite.h"
#include "VBO.h"
#include "VAO.h"
#include "Shader.h"
#include <mutex>

constexpr int32_t chunk_width = 16;
constexpr int32_t chunk_depth = 16;
constexpr int32_t column_height = 32 * 16; // in chunks
constexpr int32_t chunk_height = column_height * chunk_width;
constexpr int32_t total_blocks = column_height * chunk_width * chunk_depth;
constexpr int32_t sea_level = 0;
constexpr int32_t height_offset = 100;
constexpr int32_t stone_threshold = 350;
constexpr uint8_t power_factor = 2;
constexpr uint8_t division_factor = 10;
constexpr uint8_t max_height = 511;

struct loaded_chunks
{
	std::vector<glm::ivec2> positions{};
	std::vector<uint32_t> vaoIds{};
	std::vector<uint32_t> rendered_faces{};
	std::vector<uint32_t> vboIds{};
};

enum block_type : uint8_t {
	AIR_BLOCK,
	DIRT_BLOCK,
	STONE_BLOCK,
	GRASS_BLOCK,
	WATER_BLOCK,
	LOG_BLOCK,
	LEAF_BLOCK
};

struct world_structure
{
	std::vector <glm::ivec3> positions{};
	std::vector<block_type> blocks{};
	world_structure(const std::vector<glm::ivec3>& positions,const std::vector<block_type>& blocks) : positions(positions),blocks(blocks) {}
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
	DIRT_TEXTURE = 2,
	FULL_GRASS_TEXTURE = 0,
	GRASS_SIDE_TEXTURE = 3,
	STONE_TEXTURE = 1,
	WATER_TEXTURE = 222,
	SIDE_LOG_TEXTURE = 20,
	TOP_LOG_TEXTURE = 21,
	LEAF_TEXTURE = 52
};

struct chunks_data
{
	std::vector<VAO> vaos{};
	std::vector<uint32_t> rendered_faces{};
};

float sampleTerrainNoise(FastNoiseLite& noise,const int& x,const int& y)
{
	return (noise.GetNoise(static_cast<float>(x), static_cast<float>(y)) + 1.0f)/2.0f;
}

bool isTransparent(const uint8_t& block)
{
	if (block == AIR_BLOCK)
		return true;
	if (block == WATER_BLOCK)
		return true;
	if (block == LEAF_BLOCK)
		return true;
	return false;
}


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
	srand(glfwGetTime());
	int count = 0;
	for (int noiseX = beginX; noiseX < beginX + chunk_width; noiseX++)
	{
		for (int noiseZ = beginZ; noiseZ < beginZ + chunk_depth; noiseZ++)
		{
			float sampledNoiseValue = sampleTerrainNoise(noise, noiseX, noiseZ);
			//float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(noiseX) / division_factor, static_cast<float>(noiseZ) / division_factor);
			//noiseGotNoiseValue += 1.0f;
			//noiseGotNoiseValue /= 2.0f;
			int noise_height = std::pow(sampledNoiseValue, power_factor) * max_height;
			int current_height = column_height-1;
			while (current_height)
			{
				int index = map_3d_index(glm::ivec3(chunk_position.x < 0 ? noiseX-beginX : noiseX % chunk_width, current_height, chunk_position.y < 0 ? noiseZ-beginZ : noiseZ % chunk_depth));
				if (current_height < sea_level && current_height > noise_height && chunk_block_buffer[index] == block_type::AIR_BLOCK)
					chunk_block_buffer[index] = block_type::WATER_BLOCK;
				else if (current_height <= noise_height && current_height >= stone_threshold)
					chunk_block_buffer[index] = block_type::STONE_BLOCK;
				else if (current_height <= noise_height)
				{
					chunk_block_buffer[index] = block_type::DIRT_BLOCK;
					int tree_chance = rand() % 10000;
					if (current_height > sea_level && current_height == noise_height && tree_chance > 9900)
					{
						glm::ivec3 pos = map_index_3d(index);
						int random_tree_height = rand() % 10 + 5;
						for (int y = 1; y <= random_tree_height; y++)
						{
							glm::ivec3 newPos = pos + glm::ivec3(0.0, y, 0.0);
							int treePosInArray = map_3d_index(newPos);
							assert(treePosInArray >= 0 && treePosInArray < total_blocks);
							chunk_block_buffer[treePosInArray] = block_type::LOG_BLOCK;
						}
						for (int y = random_tree_height + 1; y <= random_tree_height + 4; y++)
						{
							glm::ivec3 newPos = pos + glm::ivec3(0.0, y, 0.0);
							int leafPosInArray = map_3d_index(newPos);
							assert(leafPosInArray >= 0 && leafPosInArray < total_blocks);
							chunk_block_buffer[leafPosInArray] = block_type::LEAF_BLOCK;
						}
						for(int x : {-1,0,1})
							for(int z : {-1,0,1})
								for (int y = random_tree_height - 4; y <= random_tree_height + 2; y++)
								{
									if (x == 0 && z == 0)
										continue;
									glm::ivec3 newPos = pos + glm::ivec3(x, y, z);
									int leafPosInArray = map_3d_index(newPos);
									if (!(leafPosInArray >= 0 && leafPosInArray < total_blocks))
										continue;
									chunk_block_buffer[leafPosInArray] = block_type::LEAF_BLOCK;
								}
					}
				}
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
		const int beginX = chunk_pos.x * chunk_width;
		const int beginZ = chunk_pos.y * chunk_depth;

		float sampledNoiseValue = sampleTerrainNoise(noise,beginX + in_chunk_offset.x,beginZ - 1);

		//float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(beginX + in_chunk_offset.x) / division_factor, static_cast<float>(beginZ - 1) / division_factor);
		//noiseGotNoiseValue += 1.0f;
		//noiseGotNoiseValue /= 2.0f;
		int noiseHeight = std::pow(sampledNoiseValue, power_factor) * max_height;

		if (noiseHeight >= in_chunk_offset.y)
			return block_type::DIRT_BLOCK;
		else if (in_chunk_offset.y > noiseHeight && in_chunk_offset.y <= sea_level)
			return block_type::WATER_BLOCK;
		return block_type::AIR_BLOCK;
	}
	
	// generate the column in the front chunk
	if (in_chunk_offset.z > 15)
	{
		const int beginX = chunk_pos.x * chunk_width;
		const int beginZ = chunk_pos.y * chunk_depth;

		float sampledNoiseValue = sampleTerrainNoise(noise, beginX + in_chunk_offset.x, beginZ + chunk_depth);
		//float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(beginX + in_chunk_offset.x) / division_factor, static_cast<float>(beginZ + chunk_depth) / division_factor);
		//noiseGotNoiseValue += 1.0f;
		//noiseGotNoiseValue /= 2.0f;
		int noiseHeight = std::pow(sampledNoiseValue, power_factor) * max_height;

		if (noiseHeight >= in_chunk_offset.y)
			return block_type::DIRT_BLOCK;
		else if (in_chunk_offset.y > noiseHeight && in_chunk_offset.y <= sea_level)
			return block_type::WATER_BLOCK;
		return block_type::AIR_BLOCK;

	}

	if (in_chunk_offset.x < 0)
	{
		int beginX = chunk_pos.x * chunk_width;
		int beginZ = chunk_pos.y * chunk_depth;

		float sampledNoiseValue = sampleTerrainNoise(noise, beginX - 1, beginZ + in_chunk_offset.z);
		//float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(beginX - 1) / division_factor, static_cast<float>(beginZ + in_chunk_offset.z) / division_factor);
		//noiseGotNoiseValue += 1.0f;
		//noiseGotNoiseValue /= 2.0f;
		int noiseHeight = std::pow(sampledNoiseValue, power_factor) * max_height;

		if (noiseHeight >= in_chunk_offset.y)
			return block_type::DIRT_BLOCK;
		else if (in_chunk_offset.y > noiseHeight && in_chunk_offset.y <= sea_level)
			return block_type::WATER_BLOCK;
		return block_type::AIR_BLOCK;
	}

	if (in_chunk_offset.x > 15)
	{
		int beginX = chunk_pos.x * chunk_width;
		int beginZ = chunk_pos.y * chunk_depth;

		float sampledNoiseValue = sampleTerrainNoise(noise, beginX + chunk_width, beginZ + in_chunk_offset.z);
		//float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(beginX + chunk_width) / division_factor, static_cast<float>(beginZ + in_chunk_offset.z) / division_factor);
		//noiseGotNoiseValue += 1.0f;
		//noiseGotNoiseValue /= 2.0f;
		int noiseHeight = std::pow(sampledNoiseValue, power_factor) * max_height;

		if (noiseHeight >= in_chunk_offset.y)
			return block_type::DIRT_BLOCK;
		else if (in_chunk_offset.y > noiseHeight && in_chunk_offset.y <= sea_level)
			return block_type::WATER_BLOCK;
		return block_type::AIR_BLOCK;
	}

	if (in_chunk_offset.y <= 0)
		return block_type::DIRT_BLOCK;

	if (in_chunk_offset.y > 511)
		return block_type::AIR_BLOCK;
	return block_buffer[map_3d_index(in_chunk_offset)];
}

constexpr inline uint8_t get_block_lerped(uint8_t block_buffer[total_blocks], const glm::ivec2& chunk_pos, const glm::ivec3& in_chunk_offset, FastNoiseLite& noise)
{
	// generate the column in the back chunk
	if (in_chunk_offset.z < 0)
	{
		const int beginX = chunk_pos.x * chunk_width;
		const int beginZ = chunk_pos.y * chunk_depth;

		float sampledNoiseValue = 0.0f;
		//= sampleTerrainNoise(noise, beginX + in_chunk_offset.x, beginZ - 1);


		//float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(beginX + in_chunk_offset.x) / division_factor, static_cast<float>(beginZ - 1) / division_factor);
		//noiseGotNoiseValue += 1.0f;
		//noiseGotNoiseValue /= 2.0f;
		int noiseHeight = std::pow(sampledNoiseValue, power_factor) * max_height;

		if (noiseHeight >= in_chunk_offset.y)
			return block_type::DIRT_BLOCK;
		else if (in_chunk_offset.y > noiseHeight && in_chunk_offset.y <= sea_level)
			return block_type::WATER_BLOCK;
		return block_type::AIR_BLOCK;
	}

	// generate the column in the front chunk
	if (in_chunk_offset.z > 15)
	{
		const int beginX = chunk_pos.x * chunk_width;
		const int beginZ = chunk_pos.y * chunk_depth;

		float sampledNoiseValue = sampleTerrainNoise(noise, beginX + in_chunk_offset.x, beginZ + chunk_depth);
		//float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(beginX + in_chunk_offset.x) / division_factor, static_cast<float>(beginZ + chunk_depth) / division_factor);
		//noiseGotNoiseValue += 1.0f;
		//noiseGotNoiseValue /= 2.0f;
		int noiseHeight = std::pow(sampledNoiseValue, power_factor) * max_height;

		if (noiseHeight >= in_chunk_offset.y)
			return block_type::DIRT_BLOCK;
		else if (in_chunk_offset.y > noiseHeight && in_chunk_offset.y <= sea_level)
			return block_type::WATER_BLOCK;
		return block_type::AIR_BLOCK;

	}

	if (in_chunk_offset.x < 0)
	{
		int beginX = chunk_pos.x * chunk_width;
		int beginZ = chunk_pos.y * chunk_depth;

		float sampledNoiseValue = sampleTerrainNoise(noise, beginX - 1, beginZ + in_chunk_offset.z);
		//float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(beginX - 1) / division_factor, static_cast<float>(beginZ + in_chunk_offset.z) / division_factor);
		//noiseGotNoiseValue += 1.0f;
		//noiseGotNoiseValue /= 2.0f;
		int noiseHeight = std::pow(sampledNoiseValue, power_factor) * max_height;

		if (noiseHeight >= in_chunk_offset.y)
			return block_type::DIRT_BLOCK;
		else if (in_chunk_offset.y > noiseHeight && in_chunk_offset.y <= sea_level)
			return block_type::WATER_BLOCK;
		return block_type::AIR_BLOCK;
	}

	if (in_chunk_offset.x > 15)
	{
		int beginX = chunk_pos.x * chunk_width;
		int beginZ = chunk_pos.y * chunk_depth;

		float sampledNoiseValue = sampleTerrainNoise(noise, beginX + chunk_width, beginZ + in_chunk_offset.z);
		//float noiseGotNoiseValue = noise.GetNoise(static_cast<float>(beginX + chunk_width) / division_factor, static_cast<float>(beginZ + in_chunk_offset.z) / division_factor);
		//noiseGotNoiseValue += 1.0f;
		//noiseGotNoiseValue /= 2.0f;
		int noiseHeight = std::pow(sampledNoiseValue, power_factor) * max_height;

		if (noiseHeight >= in_chunk_offset.y)
			return block_type::DIRT_BLOCK;
		else if (in_chunk_offset.y > noiseHeight && in_chunk_offset.y <= sea_level)
			return block_type::WATER_BLOCK;
		return block_type::AIR_BLOCK;
	}

	if (in_chunk_offset.y <= 0)
		return block_type::DIRT_BLOCK;

	if (in_chunk_offset.y > 511)
		return block_type::AIR_BLOCK;
	return block_buffer[map_3d_index(in_chunk_offset)];
}
inline uint32_t compress_face(const uint8_t& texture_index,face_type face, const glm::uvec3& pos)//,const uint32_t& x,const uint32_t& y,const uint32_t& z)
{
	uint32_t compressed_face = 0x00000000;
	compressed_face |= pos.x | pos.y << 4 | pos.z << 13 | face << 17 | texture_index << 20;
	return compressed_face;
}
void generate_chunk_mesh(const glm::ivec2& in_world_chunk_offset, uint8_t chunk_block_buffer[total_blocks],std::vector<uint32_t>& outputFaceBuffer,FastNoiseLite& noise)
{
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
			if (isTransparent(left_block))
				outputFaceBuffer.push_back(compress_face(texture_type::GRASS_SIDE_TEXTURE, face_type::LEFT_FACE, in_chunk_pos));
			if (isTransparent(right_block))
				outputFaceBuffer.push_back(compress_face(texture_type::GRASS_SIDE_TEXTURE, face_type::RIGHT_FACE, in_chunk_pos));
			if (isTransparent(top_block))
				outputFaceBuffer.push_back(compress_face(texture_type::FULL_GRASS_TEXTURE, face_type::TOP_FACE, in_chunk_pos));
			if (isTransparent(bottom_block))
				outputFaceBuffer.push_back(compress_face(texture_type::DIRT_TEXTURE, face_type::BOTTOM_FACE, in_chunk_pos));
			if (isTransparent(front_block))
				outputFaceBuffer.push_back(compress_face(texture_type::GRASS_SIDE_TEXTURE, face_type::FRONT_FACE, in_chunk_pos));
			if (isTransparent(back_block))
				outputFaceBuffer.push_back(compress_face(texture_type::GRASS_SIDE_TEXTURE,face_type::BACK_FACE, in_chunk_pos));
			break;
		case block_type::WATER_BLOCK:
			if (top_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::WATER_TEXTURE, face_type::TOP_FACE, in_chunk_pos));
			break;
		case block_type::STONE_BLOCK:
			if (isTransparent(left_block))
				outputFaceBuffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::LEFT_FACE, in_chunk_pos));
			if (isTransparent(right_block))
				outputFaceBuffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::RIGHT_FACE, in_chunk_pos));
			if (isTransparent(top_block))
				outputFaceBuffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::TOP_FACE, in_chunk_pos));
			if (isTransparent(bottom_block))
				outputFaceBuffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::BOTTOM_FACE, in_chunk_pos));
			if (isTransparent(front_block))
				outputFaceBuffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::FRONT_FACE, in_chunk_pos));
			if (isTransparent(back_block))
				outputFaceBuffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::BACK_FACE, in_chunk_pos));
			break;
		case block_type::LOG_BLOCK:
			if (isTransparent(left_block))
				outputFaceBuffer.push_back(compress_face(texture_type::SIDE_LOG_TEXTURE, face_type::LEFT_FACE, in_chunk_pos));
			if (isTransparent(right_block))
				outputFaceBuffer.push_back(compress_face(texture_type::SIDE_LOG_TEXTURE, face_type::RIGHT_FACE, in_chunk_pos));
			if (isTransparent(top_block))
				outputFaceBuffer.push_back(compress_face(texture_type::TOP_LOG_TEXTURE, face_type::TOP_FACE, in_chunk_pos));
			if (isTransparent(bottom_block))
				outputFaceBuffer.push_back(compress_face(texture_type::TOP_LOG_TEXTURE, face_type::BOTTOM_FACE, in_chunk_pos));
			if (isTransparent(front_block))
				outputFaceBuffer.push_back(compress_face(texture_type::SIDE_LOG_TEXTURE, face_type::FRONT_FACE, in_chunk_pos));
			if (isTransparent(back_block))
				outputFaceBuffer.push_back(compress_face(texture_type::SIDE_LOG_TEXTURE, face_type::BACK_FACE, in_chunk_pos));
			break;
		case block_type::LEAF_BLOCK:
				outputFaceBuffer.push_back(compress_face(texture_type::LEAF_TEXTURE, face_type::LEFT_FACE, in_chunk_pos));
				outputFaceBuffer.push_back(compress_face(texture_type::LEAF_TEXTURE, face_type::RIGHT_FACE, in_chunk_pos));
				outputFaceBuffer.push_back(compress_face(texture_type::LEAF_TEXTURE, face_type::TOP_FACE, in_chunk_pos));
				outputFaceBuffer.push_back(compress_face(texture_type::LEAF_TEXTURE, face_type::BOTTOM_FACE, in_chunk_pos));
				outputFaceBuffer.push_back(compress_face(texture_type::LEAF_TEXTURE, face_type::FRONT_FACE, in_chunk_pos));
				outputFaceBuffer.push_back(compress_face(texture_type::LEAF_TEXTURE, face_type::BACK_FACE, in_chunk_pos));
			break;
		default:
			break;
		}
	}
}


static void generate_chunk_mesh_thread_proc(int32_t begin, int32_t end, const glm::ivec2& in_world_chunk_offset, uint8_t* chunk_block_buffer, std::vector<uint32_t>& outputFaceBuffer, FastNoiseLite& noise)
{
	for (int i = begin; i < end; i++)
	{
		if (chunk_block_buffer[i] == block_type::AIR_BLOCK)
			continue;

		glm::ivec3 in_chunk_pos = map_index_3d(i);
		uint8_t current_block = chunk_block_buffer[i];

		uint8_t left_block = get_block(chunk_block_buffer, in_world_chunk_offset, in_chunk_pos - glm::ivec3(1, 0, 0), noise);
		uint8_t right_block = get_block(chunk_block_buffer, in_world_chunk_offset, in_chunk_pos + glm::ivec3(1, 0, 0), noise);
		uint8_t top_block = get_block(chunk_block_buffer, in_world_chunk_offset, in_chunk_pos + glm::ivec3(0, 1, 0), noise);
		uint8_t bottom_block = get_block(chunk_block_buffer, in_world_chunk_offset, in_chunk_pos - glm::ivec3(0, 1, 0), noise);
		uint8_t front_block = get_block(chunk_block_buffer, in_world_chunk_offset, in_chunk_pos + glm::ivec3(0, 0, 1), noise);
		uint8_t back_block = get_block(chunk_block_buffer, in_world_chunk_offset, in_chunk_pos - glm::ivec3(0, 0, 1), noise);

		switch (current_block)
		{
		case block_type::DIRT_BLOCK:
			if (left_block == block_type::AIR_BLOCK || left_block == WATER_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::GRASS_SIDE_TEXTURE, face_type::LEFT_FACE, in_chunk_pos));
			if (right_block == block_type::AIR_BLOCK || right_block == WATER_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::GRASS_SIDE_TEXTURE, face_type::RIGHT_FACE, in_chunk_pos));
			if (top_block == block_type::AIR_BLOCK || top_block == WATER_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::LEAF_TEXTURE, face_type::TOP_FACE, in_chunk_pos));
			if (bottom_block == block_type::AIR_BLOCK || bottom_block == WATER_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::DIRT_TEXTURE, face_type::BOTTOM_FACE, in_chunk_pos));
			if (front_block == block_type::AIR_BLOCK || front_block == WATER_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::GRASS_SIDE_TEXTURE, face_type::FRONT_FACE, in_chunk_pos));
			if (back_block == block_type::AIR_BLOCK || back_block == WATER_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::GRASS_SIDE_TEXTURE, face_type::BACK_FACE, in_chunk_pos));
			break;
		case block_type::WATER_BLOCK:
			if (top_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::WATER_TEXTURE, face_type::TOP_FACE, in_chunk_pos));
			break;
		case block_type::STONE_BLOCK:
			if (left_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::LEFT_FACE, in_chunk_pos));
			if (right_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::RIGHT_FACE, in_chunk_pos));
			if (top_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::TOP_FACE, in_chunk_pos));
			if (bottom_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::BOTTOM_FACE, in_chunk_pos));
			if (front_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::FRONT_FACE, in_chunk_pos));
			if (back_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::STONE_TEXTURE, face_type::BACK_FACE, in_chunk_pos));
			break;
		case block_type::LOG_BLOCK:
			if (left_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::SIDE_LOG_TEXTURE, face_type::LEFT_FACE, in_chunk_pos));
			if (right_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::SIDE_LOG_TEXTURE, face_type::RIGHT_FACE, in_chunk_pos));
			if (top_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::TOP_LOG_TEXTURE, face_type::TOP_FACE, in_chunk_pos));
			if (bottom_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::TOP_LOG_TEXTURE, face_type::BOTTOM_FACE, in_chunk_pos));
			if (front_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::SIDE_LOG_TEXTURE, face_type::FRONT_FACE, in_chunk_pos));
			if (back_block == block_type::AIR_BLOCK)
				outputFaceBuffer.push_back(compress_face(texture_type::SIDE_LOG_TEXTURE, face_type::BACK_FACE, in_chunk_pos));
			break;
		default:
			break;
		}
	}
}
void generate_chunk_mesh_threaded(const glm::ivec2& in_world_chunk_offset, uint8_t chunk_block_buffer[total_blocks], std::vector<uint32_t>& outputFaceBuffer, FastNoiseLite& noise,int num_threads)
{
	std::vector<std::thread> threads;
	threads.reserve(num_threads);
	for (int i = 0; i < num_threads; i++)
		threads.emplace_back();
	for (int i = 0; i < num_threads-1; i++)
	{
		int begin = (i * total_blocks) / num_threads;
		int end = ((i + 1) * total_blocks) / num_threads;
		threads[i] = std::thread(generate_chunk_mesh_thread_proc, begin, end, std::ref(in_world_chunk_offset), chunk_block_buffer, std::ref(outputFaceBuffer), std::ref(noise));
	}
	threads[num_threads - 1] = std::thread(generate_chunk_mesh_thread_proc, ((num_threads - 1) * total_blocks) / num_threads, total_blocks, std::ref(in_world_chunk_offset), chunk_block_buffer, std::ref(outputFaceBuffer), std::ref(noise));

	for (int i = 0; i < num_threads; i++)
		threads[i].join();
}


uint32_t send_chunk_mesh(std::vector<uint32_t>& compressed_face_buffer, std::vector<uint32_t>& vaoIdsBuffer)
{
	if (compressed_face_buffer.empty())
		return 0;
	VertexFormat<uint32_t> format({ 1 });
	uint32_t vaoId{};
	glGenVertexArrays(1, &vaoId);
	glBindVertexArray(vaoId);
	VBO<uint32_t> vbo(compressed_face_buffer, format, true);
	glBindVertexArray(0);
	vbo.unbind();
	vaoIdsBuffer.push_back(vaoId);
	return compressed_face_buffer.size();
}
void draw_chunk_mesh(Shader& shader,const uint32_t& vaoId,const glm::vec3& chunk_offset,uint32_t rendered_faces)
{
	shader.setUniformVec3("chunkOffset", chunk_offset);
	glBindVertexArray(vaoId); 
	glDrawArraysInstanced(GL_TRIANGLES, 0, 6, rendered_faces);
	glBindVertexArray(0);
}


constexpr int32_t samplingDensity = 4;
constexpr int32_t getLineSampledPoints() {
	int32_t counter = 0;
	for (int i = 0; i < chunk_width; i++)
		if (i % (samplingDensity + 1)) counter++;
	return counter;
}
constexpr int32_t lineSampledPoints = getLineSampledPoints();
constexpr int32_t numSamplePoints = lineSampledPoints*lineSampledPoints;

inline float lerp(const uint32_t& begin, const uint32_t& end, const uint32_t& samplePoint, const float& valueBegin, const float& valueEnd)
{
	//assert(begin < samplePoint && samplePoint < end);
	// might cause a hazard if the numbers get big enough
	// overflow type shi
	float intervalLength = end - begin;
	return ((end - samplePoint) / intervalLength) * valueBegin + ((samplePoint - begin) / intervalLength) * valueEnd;
}


void generate_chunk_column_bilerp(const glm::ivec2& chunk_position, uint8_t chunk_block_buffer[column_height * chunk_width * chunk_depth], FastNoiseLite& noise) {
	const int beginX = chunk_position.x * chunk_width;
	const int beginZ = chunk_position.y * chunk_depth;
	 
	float heightMapF[chunk_width * chunk_depth]{};
	int samplePointsIndicies[numSamplePoints]{}; // TO DO: calculate for general case just want to see how it works for now
	int index = 0;
	// sample the points
	for (int z = 0; z < chunk_depth; z += (samplingDensity + 1)) {
		for (int x = 0; x < chunk_width; x += (samplingDensity + 1)) {
			heightMapF[z * chunk_width + x] = sampleTerrainNoise(noise, x + beginX, z + beginZ);
			samplePointsIndicies[index] = z * chunk_width + x;
			index++;
		}
	}

	// first lerp each horizontally
	for (int i = 0; i < numSamplePoints-1; i++) {
		if ((i + 1) % 4 == 0) i++;
		int begin = samplePointsIndicies[i] + 1;
		int end = samplePointsIndicies[i + 1];
		for (int j = begin; j < end; j++)
			heightMapF[j] = lerp((begin-1) % chunk_width, end % chunk_width, j % chunk_width, heightMapF[begin-1], heightMapF[end]);
	}

	// then vertically
	int startZ = 0;
	int endZ = samplingDensity + 1;
	
	constexpr int unlerpedZlines[] = {1,2,3,4,6,7,8,9,11,12,13,14};

	for (int i = 0; i < 12; i++) {
		if (i % samplingDensity == 0 && i != 0) { startZ += samplingDensity + 1; endZ += samplingDensity + 1; }
		for (int x = 0; x < chunk_width; x++) {
			float value1 = heightMapF[startZ * chunk_width + x];
			float value2 = heightMapF[endZ * chunk_width + x];
			int z = unlerpedZlines[i];
			heightMapF[z * chunk_width + x] = lerp(startZ, endZ, z, value1, value2);
		}
	}

	for (int z = 0; z < chunk_depth; z++)
	{
		for (int x = 0; x < chunk_width; x++)
		{
			int noise_height = std::pow(heightMapF[z*chunk_width + x], power_factor) * max_height;
			int current_height = column_height - 1;
			while (current_height)
			{
				int index = map_3d_index(glm::ivec3(x, current_height, z));
				if (current_height < sea_level && current_height > noise_height && chunk_block_buffer[index] == block_type::AIR_BLOCK)
					chunk_block_buffer[index] = block_type::WATER_BLOCK;
				else if (current_height <= noise_height && current_height >= stone_threshold)
					chunk_block_buffer[index] = block_type::STONE_BLOCK;
				else if (current_height <= noise_height)
				{
					chunk_block_buffer[index] = block_type::DIRT_BLOCK;
					int tree_chance = rand() % 10000;
					if (current_height > sea_level && current_height == noise_height && tree_chance > 9900)
					{
						glm::ivec3 pos = map_index_3d(index);
						int random_tree_height = rand() % 10 + 5;
						for (int y = 1; y <= random_tree_height; y++)
						{
							glm::ivec3 newPos = pos + glm::ivec3(0.0, y, 0.0);
							int treePosInArray = map_3d_index(newPos);
							assert(treePosInArray >= 0 && treePosInArray < total_blocks);
							chunk_block_buffer[treePosInArray] = block_type::LOG_BLOCK;
						}
						for (int y = random_tree_height + 1; y <= random_tree_height + 4; y++)
						{
							glm::ivec3 newPos = pos + glm::ivec3(0.0, y, 0.0);
							int leafPosInArray = map_3d_index(newPos);
							assert(leafPosInArray >= 0 && leafPosInArray < total_blocks);
							chunk_block_buffer[leafPosInArray] = block_type::LEAF_BLOCK;
						}
						for (int x : {-1, 0, 1})
							for (int z : {-1, 0, 1})
								for (int y = random_tree_height - 4; y <= random_tree_height + 2; y++)
								{
									if (x == 0 && z == 0)
										continue;
									glm::ivec3 newPos = pos + glm::ivec3(x, y, z);
									int leafPosInArray = map_3d_index(newPos);
									if (!(leafPosInArray >= 0 && leafPosInArray < total_blocks))
										continue;
									chunk_block_buffer[leafPosInArray] = block_type::LEAF_BLOCK;
								}
					}
				}
				current_height--;

			}
		}
	}
}