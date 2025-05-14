#include "Rect.h"
#include "glm/glm.hpp"

std::vector<unsigned short> Rect::getVertexData()
{
	std::vector<unsigned short> solution = { topLeft,topRight,bottomLeft,bottomRight };
	return solution;
}
std::vector<unsigned int> Rect::getIndexData()
{
	std::vector<unsigned int> solution = { 0,1,2,2,3,1 };
	return solution;
}

void Rect::printRect()
{
	printf("topLeft = (%d,%d,%d) with texCoord %d\n",topLeft & 0x000F, (topLeft & 0x00F0) >> 4,(topLeft & 0x0F00) >> 8,(topLeft & 0x3000) >> 12);
	printf("topRight = (%d,%d,%d) with texCoord %d\n", topRight & 0x000F, (topRight & 0x00F0) >> 4, (topRight & 0x0F00) >> 8, (topRight & 0x3000) >> 12);
	printf("bottomLeft = (%d,%d,%d) with texCoord %d\n", bottomLeft & 0x000F, (bottomLeft & 0x00F0) >> 4, (bottomLeft & 0x0F00) >> 8, (bottomLeft & 0x3000) >> 12);
	printf("bottomRight = (%d,%d,%d) with texCoord %d\n", bottomRight & 0x000F, (bottomRight & 0x00F0) >> 4, (bottomRight & 0x0F00) >> 8, (bottomRight & 0x3000) >> 12);
}