#ifndef TEXTURE_H
#define TEXTURE_H

//#include <backends/imgui_impl_opengl3.h>
#include <glad/glad.h>
#include <stb/stb_image.h>
#include <shader.h>

namespace Texture
{
	enum class Type
	{
		Texture2D = GL_TEXTURE_2D,
		Texture3D = GL_TEXTURE_3D,
		TextureCubeMap = GL_TEXTURE_CUBE_MAP
	};

	enum class ImageFormat
	{
		None = 0,
		RGB = GL_RGB,
		RGBA = GL_RGBA,
		BGR = GL_BGR,
		BGRA = GL_BGRA
	};

	class Texture2D
	{
	public:
		// ID reference of texture
		unsigned int handle;
		GLenum type;
		// Texture image dimensions
		int width, height, nrChannels;
		// Constructor that generates a initialized texture
		Texture2D(
			const char* texture, unsigned int numTex,
			GLenum textureType,
			GLenum solt, GLenum format,
			GLenum pixelType, int renderType);

		Texture2D();

		void SetEmptyTexture(GLenum textureType, GLenum format, int textureWidth, int textureHeight, unsigned int pixelType);
		void UpdateTexture(GLenum textureType, GLenum format, int textureWidth, int textureHeight, unsigned int pixelType);

		void textureUnit(Shader& shader, const char* uniform, int unit);

		bool LoadTextureFromMemory(const void* bytes, size_t data_size, int width, int height, int nrChannels, GLenum textureType, GLenum format, GLenum pixelType, int renderType);

		void uniform(int uniformID, float unit);
		// Binds the texture as the current active GL_TEXTURE_2D texture object
		void Bind();

		// Activates texture in a specified unit
		void Activate(int unit);
		// Unbinds the texture
		void Unbind();
		// Deletes the texture
		void Delete();
	};
}

#endif