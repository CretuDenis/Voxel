#pragma once
#include <stdint.h>

class VAO
{
private:
	uint32_t vaoID;
public:
	VAO();
	void bind();
	void unbind();
};