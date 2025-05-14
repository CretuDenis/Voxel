#include "EBO.h"
#include <glad/glad.h>

EBO::EBO(const std::vector<unsigned int> data)
{
	glGenBuffers(1, &eboID);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, eboID);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned int) * data.size(), &data[0], GL_STATIC_DRAW);
}
void EBO::bind()
{
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, eboID);
}
void EBO::unbind() 
{
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}