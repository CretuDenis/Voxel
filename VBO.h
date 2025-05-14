#pragma once
#include <vector>
#include <glad/glad.h>

template<typename T> 
class VertexFormat
{
private:
	std::vector<unsigned int> attributeSizes;
public:
	VertexFormat(std::vector<unsigned int> sizes);

public:
	inline int getAttributeSize(int index) { return attributeSizes[index]; }
	int getPreviousAttributesTotalSizes(int index);
	int getTotalVertexSize();
	std::vector<unsigned int> getOffsets();
};

template<typename T>
class VBO
{
private:
	unsigned int vboID;
public:
	VBO(const std::vector<T>& data,VertexFormat<T>& format, const int instanced);
	VBO() {}
	void bind();
	void unbind();
	unsigned int getID() { return vboID; }
};


template<typename T>
int VertexFormat<T>::getPreviousAttributesTotalSizes(int index)
{
	int totalSize = 0;
	for (int i = index - 1; i >= 0; i--)
		totalSize += attributeSizes[i];
	return totalSize;
}

template<typename T>
int VertexFormat<T>::getTotalVertexSize()
{
	int totalSize = 0;
	for (int size : attributeSizes)
		totalSize += size;
	return totalSize;
}

template<typename T>
VertexFormat<T>::VertexFormat<T>(const std::vector<unsigned int> sizes)
{
	attributeSizes = sizes;
}

template<typename T>
std::vector<unsigned int> VertexFormat<T>::getOffsets()
{
	std::vector<unsigned int> solution;
	solution.push_back(0);
	for (int i = 1; i < attributeSizes.size(); i++)
	{
		int previousAttributesSizes = getPreviousAttributesTotalSizes(i);
		solution.push_back(sizeof(T) * previousAttributesSizes);
	}
	return solution;
}




template<typename T>
VBO<T>::VBO(const std::vector<T>& data, VertexFormat<T>& format,const int instanced)
{
	glGenBuffers(1, &vboID);
	glBindBuffer(GL_ARRAY_BUFFER, vboID);
	glBufferData(GL_ARRAY_BUFFER, sizeof(T) * data.size(), &data[0], GL_STATIC_DRAW);
	std::vector<unsigned int> offsets = format.getOffsets();
	for (int i = 0; i < offsets.size(); i++)
	{
		int attributeSize = format.getAttributeSize(i);
		unsigned int type = GL_FLOAT;
		if constexpr (std::is_same<T, float>::value)
			type = GL_FLOAT;
		else if constexpr (std::is_same<T, unsigned char>::value)
			type = GL_UNSIGNED_BYTE;
		else if constexpr (std::is_same<T, unsigned int>::value)
			type = GL_UNSIGNED_INT;
		else if constexpr (std::is_same<T, unsigned short>::value)
			type = GL_UNSIGNED_SHORT;
		else if constexpr (std::is_same<T, double>::value)
			type = GL_DOUBLE;
		int test = format.getTotalVertexSize() * sizeof(T);
		if (type == GL_UNSIGNED_INT || type == GL_UNSIGNED_BYTE || type == GL_UNSIGNED_SHORT)
			glVertexAttribIPointer(i, attributeSize, type, test, (void*)offsets[i]);
		else
			glVertexAttribPointer(i, attributeSize, type, GL_FALSE, test, (void*)offsets[i]);
		glEnableVertexAttribArray(i);
		if (instanced)
			glVertexAttribDivisor(i, 1);
	}
}

template<typename T>
void VBO<T>::bind()
{
	glBindBuffer(GL_ARRAY_BUFFER, vboID);
}

template<typename T>
void VBO<T>::unbind()
{
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}