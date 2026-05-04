#include <buffer.h>


RBO::RBO()
{
	glGenRenderbuffers(1, &handle);
}

void RBO::Bind()
{
	glBindRenderbuffer(GL_RENDERBUFFER, handle);
}

void RBO::SetStorage(GLenum format, int width, int height)
{
	glRenderbufferStorage(GL_RENDERBUFFER, format, width, height);
}

void RBO::Unbind()
{
	glBindRenderbuffer(GL_RENDERBUFFER, 0);
}

void RBO::Delete()
{
	glDeleteRenderbuffers(1, &handle);
}


FBO::FBO()
{
	glGenFramebuffers(1, &handle);
}

template<typename... Args>
void Attatch(Args... args)
{

}

void FBO::SetTextureAttatchment(GLenum textureType, GLenum format, int textureWidth, int textureHeight, unsigned int pixelType)
{
	texture.UpdateTexture(textureType, format, textureWidth, textureHeight, pixelType);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, textureType, texture.handle, 0);
}

// used for depth and stencil attatchment.
//void FBO::SetRBOAttatchMent()
//{
//	Bind();
//	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo.handle);
//}

void FBO::SetViewport(int width, int height)
{
	glViewport(0, 0, width, height);
}
void FBO::SetViewportA(int MinX, int MinY, int MaxX, int MaxY)
{
	glViewport(MinX, MinY, MaxX, MaxY);
}

unsigned int FBO::CheckStatus()
{
	FBOstatus = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	if (FBOstatus != GL_FRAMEBUFFER_COMPLETE)
	{
		std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << FBOstatus << std::endl;
	}
	else
	{
		std::cout << "SUCCESS::FRAMEBUFFER:: Framebuffer is complete." << std::endl;
	}
	return FBOstatus;
}

unsigned int FBO::GetStatus()
{
	return FBOstatus;
}

void FBO::Bind()
{
	glBindFramebuffer(GL_FRAMEBUFFER, handle);
}

void FBO::Unbind()
{
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void FBO::Delete()
{
	glDeleteFramebuffers(1, &handle);
}


VBO::VBO(float* vertices, unsigned long long int size)
{
	glGenBuffers(1, &handle);
	glBindBuffer(GL_ARRAY_BUFFER, handle);
	glBufferData(GL_ARRAY_BUFFER, size, vertices, 0x88E4);
}

VBO::VBO(const glm::vec3* vertices, unsigned long long int size)
{
	glGenBuffers(1, &handle);
	glBindBuffer(GL_ARRAY_BUFFER, handle);
	glBufferData(GL_ARRAY_BUFFER, size, &vertices[0], 0x88E4);
}

VBO::VBO()
{
	glGenBuffers(1, &handle);
	glBindBuffer(GL_ARRAY_BUFFER, handle);
	//glBufferData(GL_ARRAY_BUFFER, size, &vertices[0], 0x88E4);
}

void VBO::SetBufferData(float* vertices, unsigned long long int size)
{
	glBindBuffer(GL_ARRAY_BUFFER, handle);
	glBufferData(GL_ARRAY_BUFFER, size, vertices, 0x88E4);
}

void VBO::Bind()
{
	glBindBuffer(GL_ARRAY_BUFFER, handle);
}

void VBO::Unbind()
{
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void VBO::Delete()
{
	glDeleteBuffers(1, &handle);
}

EBO::EBO(unsigned int* vertices, unsigned long long int size)
{
	glGenBuffers(1, &handle);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, handle);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, size, vertices, 0x88E4);
}

EBO::EBO()
{
	glGenBuffers(1, &handle);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, handle);
	//glBufferData(GL_ARRAY_BUFFER, size, &vertices[0], 0x88E4);
}

void EBO::SetBufferData(unsigned int* indices, unsigned long long int size)
{
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, handle);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, size, indices, 0x88E4);
}

void EBO::Bind()
{
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, handle);
}

void EBO::Unbind()
{
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void EBO::Delete()
{
	glDeleteBuffers(1, &handle);
}

VAO::VAO()
{
	glGenVertexArrays(1, &handle);
}

void VAO::LinkAttrib(VBO vbo, GLuint layout, GLuint numComponents, GLenum type, unsigned long long int stride, void* offset)
{
	vbo.Bind();
	glVertexAttribPointer(layout, numComponents, type, GL_FALSE, stride, offset);
	glEnableVertexAttribArray(layout);
	vbo.Unbind();
}

void VAO::Bind()
{
	glBindVertexArray(handle);
}

void VAO::Unbind()
{
	glBindVertexArray(0);
}

void VAO::Delete()
{
	glDeleteVertexArrays(1, &handle);
}