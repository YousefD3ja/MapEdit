#include <texture.h>

Texture::Texture2D::Texture2D()
{
	glGenTextures(1, &handle);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, handle);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	glBindTexture(GL_TEXTURE_2D, 0);

}

Texture::Texture2D::Texture2D(const char* texture, unsigned int numTex, GLenum textureType, GLenum slot, GLenum format, GLenum pixelType, int renderType)
{

	// Assigns the texture type
	type = textureType;

	stbi_set_flip_vertically_on_load(true);
	unsigned char* bytes = stbi_load(texture, &width, &height, &nrChannels, 0);
	glGenTextures(numTex, &handle);
	glActiveTexture(slot);
	glBindTexture(textureType, handle);

	glTexParameteri(textureType, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
	glTexParameteri(textureType, GL_TEXTURE_MAG_FILTER, renderType);

	glTexParameteri(textureType, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(textureType, GL_TEXTURE_WRAP_T, GL_REPEAT);

	glTexImage2D(textureType, 0, GL_RGBA, width, height, 0, format, pixelType, bytes);
	glGenerateMipmap(textureType);

	stbi_image_free(bytes);
	glBindTexture(textureType, 0);

}

void Texture::Texture2D::SetEmptyTexture(GLenum textureType, GLenum format, int textureWidth, int textureHeight, unsigned int pixelType)
{
	type = textureType;
	width = textureWidth;
	height = textureHeight;
	glDeleteTextures(1, &handle);
	glGenTextures(1, &handle);
	glBindTexture(textureType, handle);
	glTexImage2D(textureType, 0, format, textureWidth, textureHeight, 0, format, pixelType, NULL);
	glTexParameteri(textureType, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(textureType, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glBindTexture(textureType, 0);
}

void Texture::Texture2D::UpdateTexture(GLenum textureType, GLenum format, int textureWidth, int textureHeight, unsigned int pixelType)
{
	type = textureType;
	width = textureWidth;
	height = textureHeight;
	/*glDeleteTextures(1, &ID);
	glGenTextures(1, &ID);*/
	glBindTexture(textureType, handle);
	glTexImage2D(textureType, 0, format, textureWidth, textureHeight, 0, format, pixelType, NULL);
	glTexParameteri(textureType, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(textureType, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glBindTexture(textureType, 0);
}

void Texture::Texture2D::textureUnit(Shader& shader, const char* uniform, int unit)
{
	// Gets the location of the uniform
	unsigned int textureUnit = glGetUniformLocation(shader.ID, uniform);
	// Activates the shader
	shader.Avtivate();

	glUniform1i(textureUnit, unit);
}

bool Texture::Texture2D::LoadTextureFromMemory(const void* data, size_t data_size, int width, int height, int nrChannels, GLenum textureType, GLenum format, GLenum pixelType, int renderType)
{
	unsigned char* image_data = stbi_load_from_memory((const stbi_uc*)data, data_size, &this->width, &this->height, NULL, this->nrChannels);
	if(image_data == NULL)
		return false;

	glBindTexture(textureType, handle);

	glTexParameteri(textureType, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(textureType, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	glPixelStorei(GL_UNPACK_ALIGNMENT, 0);
	glTexImage2D(textureType, 0, format, width, height, 0, format, pixelType, image_data);

	glBindTexture(textureType, 0);

	stbi_image_free(image_data);

	this->width = width;
	this->height = height;

	return true;

}

void Texture::Texture2D::uniform(int uniformID, float unit)
{
	glUniform1i(uniformID, unit);
}

void Texture::Texture2D::Bind()
{
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(type, handle);
}

void Texture::Texture2D::Activate(int unit)
{
	glActiveTexture(GL_TEXTURE0 + unit);
	glBindTexture(type, handle);
}

void Texture::Texture2D::Unbind()
{
	glBindTexture(type, 0);
}

void Texture::Texture2D::Delete()
{
	glDeleteTextures(1, &handle);
}