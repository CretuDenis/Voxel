#pragma once

class VAO
{
private:
	unsigned int vaoID;
public:
	VAO();
	void bind();
	void unbind();
};