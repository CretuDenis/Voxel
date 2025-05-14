#pragma once
#include <string>
#include <stdint.h>

class Texture
{
private:
	int width,height,nrChannels;
	uint32_t textureID;
public:
	Texture(const std::string& texturePath);

	void bind();
	inline uint32_t getTextureID() { return textureID; }
};