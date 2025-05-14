#pragma once
#include <vector>

class EBO
{
private:
	unsigned int eboID;
public:
	EBO(const std::vector<unsigned int> data);
	void bind();
	void unbind();
};