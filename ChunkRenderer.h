#pragma once

#include "Chunk.h"
#include "glad/glad.h"
#include "Shader.h"
#include "glm/vec3.hpp"

class ChunkRenderer
{
public:
	static void renderChunk(Shader& shader,Chunk* chunk,const glm::vec3& offset)
	{
		if (!chunk || !chunk->getRenderedFaces())
			return;
		shader.setUniformVec3("chunkOffset", offset);
		chunk->bind();
		glDrawArraysInstanced(GL_TRIANGLES, 0, 6, chunk->getRenderedFaces());
		chunk->unbind();
	}

	static void renderChunk(Shader& shader, ChunkMesh& mesh, const glm::vec3& offset)
	{
		if (!mesh.renderedFaces)
			return;
		shader.setUniformVec3("chunkOffset", offset);
		mesh.bind();
		glDrawArraysInstanced(GL_TRIANGLES, 0, 6, mesh.renderedFaces);
		mesh.unbind();
	}
};