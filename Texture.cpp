#include <glad/glad.h>
#include "Texture.h"
#include "stbi_image.h"

Texture::Texture(const std::string& texturePath)
{
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	unsigned char* textureData = stbi_load(texturePath.c_str(), &width, &height, &nrChannels, 0);
	if (!textureData)
	{
		printf("couldn't read texture");
		exit(-1);
	}
	GLint format;
	if (nrChannels == 3)
		format = GL_RGB;
	else
		format = GL_RGBA;

	glTexImage2D(GL_TEXTURE_2D, 0,format, width, height, 0,format, GL_UNSIGNED_BYTE, textureData);
	glGenerateMipmap(GL_TEXTURE_2D);
	stbi_image_free(textureData);
}

void Texture::bind()
{
	glBindTexture(GL_TEXTURE_2D, textureID);
}