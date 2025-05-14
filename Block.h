#pragma once
#include "Renderable.h"
#include <vector>

#define TOP 0
#define BOTTOM 1
#define LEFT 2
#define RIGHT 3
#define FRONT 4
#define BACK 5

class Block : Renderable
{
private:
public:
	static unsigned int getFace(const int& faceType, const int& x, const int& y, const int& z)
	{
		unsigned int face = 0x00000000;
		face |= x | y << 4 | z << 8;
		std::vector<unsigned int> result;
		face |= 0 << 15;
		switch (faceType)
		{
		case TOP:
			break;
		case BOTTOM:
			face |= BOTTOM << 12;
			break;
		case FRONT:
			face |= FRONT << 12;
			break;
		case BACK:
			face |= BACK << 12;
			break;
		case LEFT:
			face |= LEFT << 12;
			break;
		case RIGHT:
			face |= RIGHT << 12;
			break;
		default:
			break;
		}
		return face;
	}
};