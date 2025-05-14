#include "VAO.h"
#include <glad/glad.h>

VAO::VAO()
{
	glGenVertexArrays(1, &vaoID);
	glBindVertexArray(vaoID);
}

void VAO::bind()
{
	glBindVertexArray(vaoID);
}

void VAO::unbind()
{
	glBindVertexArray(0);
}