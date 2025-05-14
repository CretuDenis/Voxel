#pragma once

#include <vector>

class Rect
{
private:
	unsigned short topLeft;
	unsigned short topRight;
	unsigned short bottomLeft;
	unsigned short bottomRight;
public:
	// offsets numbs between 0-15 -> 1 nible to represent the offset in a 16x16x16 chunk
	// orientations describes which face is it in a cube -> front face back face: num between 0 and 5
	// texture type which texture in the texture sheet does this rectangle posses
	Rect(const unsigned int& xOffset, const unsigned int& yOffset, const unsigned int& zOffset)
	{
		topLeft = topRight = bottomLeft = bottomRight = 0x0000;

		topLeft |= xOffset | yOffset << 4 | zOffset << 8;
		topRight |= ((xOffset + 1) % 16) | yOffset << 4 | zOffset << 8 | 1 << 12;
		bottomLeft |= xOffset | ((yOffset+1)%16) << 4 | zOffset << 8 | 2 << 12;
		bottomRight |= ((xOffset + 1) % 16) | ((yOffset + 1) % 16) << 4 | zOffset << 8 | 3 << 12;
	}
	
	std::vector<unsigned short> getVertexData();
	std::vector<unsigned int> getIndexData();

	void printRect();
};