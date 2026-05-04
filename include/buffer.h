#ifndef BUFFERS_H
#define BUFFERS_H

#include <texture.h>
#include <glad/glad.h>
#include <glm/glm.hpp> // Include GLM for glm::vec3

//#including "backends/imgui_impl_opengl3_loader.h"

class VBO
{
	public:

		// ID reference of VBO
		unsigned int handle;

		// Constructor that generates a VBO ID
		VBO(float* vertices, unsigned long long int size);
		
		// Add this constructor to VBO to support passing glm::vec3* data
		VBO(const glm::vec3* vertices, unsigned long long int size);
		VBO();

		void SetBufferData(float* vertices, unsigned long long int size);

		// Binds VBO
		void Bind();

		// Unbinds VBO
		void Unbind();

		// Deletes VBO
		void Delete();
};

class EBO
{
	public:
		// ID reference of EBO
		unsigned int handle;

		// Constructor that generates a EBO ID
		EBO(unsigned int* indices, unsigned long long int size);

		EBO();

		void SetBufferData(unsigned int* indices, unsigned long long int size);
		// Binds EBO
		void Bind();

		// Unbinds EBO
		void Unbind();

		// Deletes EBO
		void Delete();
};

class VAO
{
	public:

		// ID reference of VAO
		unsigned int handle;

		// Constructor that generates a VAO ID
		VAO();
		// Links VBO to VAO
		void LinkAttrib(VBO vbo, GLuint layout, GLuint numComponents, GLenum type, unsigned long long int stride, void* offset);

		// Binds VAO
		void Bind();

		// Unbinds VAO
		void Unbind();

		// Deletes VAO
		void Delete();
};

enum TEXTURE_TYPE
{
	TEXTURE_1D = 0x01,
	TEXTURE_2D = 0x02,
	TEXTURE_3D = 0x03
};

class RBO
{
public:
	unsigned int handle;
	RBO();
	void SetStorage(GLenum format, int width, int height);
	void Bind();
	void Unbind();
	void Delete();
};

class FBO
{
	public:
		unsigned int handle;
		unsigned int FBOstatus = 0;
		Texture::Texture2D texture;
		FBO();
		void SetTextureAttatchment(GLenum textureType, GLenum format, int textureWidth, int textureHeight, unsigned int pixelType);
		void SetViewport(int width, int height);
		void SetViewportA(int MinX, int MinY, int MAXX, int MaxY);
		unsigned int CheckStatus();
		unsigned int GetStatus();
		void Bind();
		void Unbind();
		void Delete();
};

#endif