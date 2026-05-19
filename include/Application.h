#ifndef APPPLICATION_H
#define APPPLICATION_H

#include <string>
#include <vector>
#include <memory>
#include <iostream>
#include <format>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "glm/glm.hpp"
#include <stdio.h>
#include <buffer.h>
#include <texture.h>
#include <GLFW/glfw3.h>
#include <shader.h>
#include "Layer.h"

class Layer;

class Application
{
public:
	float zoom = 180.0f;
	glm::mat4 CameraTransform = glm::mat4(1.0f);
	Application() = default;
	Application(int width, int height, const char* title, GLFWmonitor* monitor, GLFWwindow* SharedWindow)
	{
		m_WindowHandle = glfwCreateWindow(width, height, title, monitor, SharedWindow);
		if (m_WindowHandle == nullptr)
		{
			std::cout << "Failed to create GLFW window" << std::endl;
			exit(1);
		}
	}
	~Application() = default;

	// App Update
	void Update()
	{

		bool IsValidLayer = true;
		auto layers = m_LayerStack;
		for (auto& layer : layers)
		{
			if (!layer) continue;
			layer->OnUpdate(IsValidLayer);
			if (!layer) continue;
			if(IsValidLayer)
				layer->OnUIRender();
			IsValidLayer = true;
		}

	}

	void loadShader(std::string path)
	{
		m_shaders.emplace_back(std::make_shared<Shader>(path, new Shader::ShaderProgramSource(), this));
	}

	template<typename T>
	std::vector<std::shared_ptr<T>>& GetShaders()
	{
		return m_shaders;
	}

	template<typename T>
	std::shared_ptr<T> GetShader(unsigned int id)
	{
		return std::dynamic_pointer_cast<T>(m_shaders.at(id));
	}

	void DeleteShader(unsigned int id)
	{
		for(auto it = m_shaders.begin(); it != m_shaders.end(); ++it)
		{
			if((*it)->ID == id)
			{
				if(*it)
				{
					(*it)->DeleteShader();
					m_shaders.erase(it);
					return;
				}
			}
		}
	}

	void test()
	{
		std::cout << "Test function called!" << std::endl;
	}

	void ShutDown()
	{
		for (auto& layer : m_LayerStack)
		{
			layer->OnDetach();
		}
		glfwDestroyWindow(m_WindowHandle);
	}

	// Makes a layer and pushes it to the stack, returns the layer ID
	template<typename T>
	size_t MakeLayer(const std::string& name)
	{
		// Todo: Check if layer with same name already exists, if so return that layer's ID instead of creating a new one
		// Or: return a warning or error code, or throw an exception
		for (auto& layer : m_LayerStack) if (std::dynamic_pointer_cast<T>(layer) != nullptr) {
			if (std::dynamic_pointer_cast<T>(layer)->p_Name == name)
			{
				std::cerr << "Layer with name " << name << " already exists!" << std::endl;
				m_LayerStack.emplace_back(std::make_shared<T>(this, name+std::string(""+m_LayerStack.back()->pID), m_LayerStack.back()->pID + 1));
				m_LayerStack.back()->OnAttach();
				return std::dynamic_pointer_cast<T>(m_LayerStack.back())->pID;
			}
			//return std::dynamic_pointer_cast<T>(layer)->pID;
		}
		static_assert(std::is_base_of<Layer, T>::value, "Created type is not subclass of Layer!");
		if (m_LayerStack.empty()) m_LayerStack.emplace_back(std::make_shared<T>(this, name, 0));
		else m_LayerStack.emplace_back(std::make_shared<T>(this, name, m_LayerStack.back()->pID + 1));
		m_LayerStack.back()->OnAttach();
		return std::dynamic_pointer_cast<T>(m_LayerStack.back())->pID;
	}

	void RemoveLayer(size_t id)
	{
		for (auto it = m_LayerStack.begin(); it != m_LayerStack.end(); ++it)
		{
			if ((*it)->pID == id)
			{
				(*it)->OnDetach();
				m_LayerStack.erase(it);
				return;
			}
		}
		std::cout << "Layer with id: " << id << " not found!" << std::endl;
	}

	template<typename T>
	std::shared_ptr<T> GetLayerByID(size_t id)
	{
		for (auto& layer : m_LayerStack)
		{
			//std::cout << layer->p_Name << "\n";
			if (std::dynamic_pointer_cast<T>(layer)->pID == id)
			{
				return std::dynamic_pointer_cast<T>(layer);
			}
		}
		std::cout << "Layer with id: " << id << " not found!" << std::endl;
		return nullptr;
	}

	template<typename T>
	std::shared_ptr<T> GetLayerByName(const std::string& name)
	{
		for (auto& layer : m_LayerStack)
		{
			//std::cout << layer->p_Name << "\n";
			if (std::dynamic_pointer_cast<T>(layer)->p_Name == name)
			{
				return std::dynamic_pointer_cast<T>(layer);
			}
		}
		std::cout << "Layer with name " << name << " not found!" << std::endl;
		return nullptr;
	}

	template<typename T>
	std::shared_ptr<T> GetLayerByType()
	{
		for (auto& layer : m_LayerStack)
		{
			if (std::dynamic_pointer_cast<T>(layer))
			{
				return std::dynamic_pointer_cast<T>(layer);
			}
		}
		return nullptr;
	}

	void PushLayer(const std::shared_ptr<Layer>& layer)
	{
		m_LayerStack.emplace_back(layer);
		m_LayerStack.back()->OnAttach();
	}

	template<typename T>
	void PushLayer()
	{
		static_assert(std::is_base_of<Layer, T>::value, "Pushed type is not subclass of Layer!");
		auto layer = std::make_shared<T>(this);
		m_LayerStack.emplace_back(layer);
		layer->OnAttach();
	}

	template<typename T>
	T* GetLayerInfoByName(const std::string& name)
	{
		std::cout << m_LayerStack.size() << std::endl;
		for (auto& layer : m_LayerStack)
		{
			if (layer->info.Name == name)
				return layer->GetInfoStruct();
			//std::cout << "Layer Name: " << layer->info.name << std::endl;
		}
	}

	template<typename T, typename I>
	void SetLayerInfoByName(const std::string& name, I& info)
	{
		if (!m_LayerStack.empty())
		{
			m_LayerStack.back()->info.Name = name;
		}
		for (auto& layer : m_LayerStack)
		{
			if (layer->p_Name == name)
				(layer)->info = info;
			std::cout << "Layer Name: " << layer->info.Name << std::endl;
		}
	}

	template<typename T>
	std::shared_ptr<T> GetLayerByPID(unsigned int _id)
	{
		static_assert(std::is_base_of<Layer, T>::value, "T is not derived from Layer");
		for (auto& _layer : m_LayerStack)
		{
			if (_layer->pID == _id)
			{
				assert(std::dynamic_pointer_cast<T>(_layer) != nullptr, "The Layer with id:" + _id + ", is not of type T.");
				return std::dynamic_pointer_cast<T>(_layer);
			}
		}
	}

	std::vector<std::shared_ptr<Layer>>& GetLayerStack() { return m_LayerStack; }

	/*void PushLayer(const std::shared_ptr<Layer> layer)
	{
		m_LayerStack.emplace_back(layer);
		layer->OnAttach();
	}*/

	void MakeContextCurrent()
	{
		glfwMakeContextCurrent(m_WindowHandle);
	}

	GLFWwindow* GetWindowHandle() const { return m_WindowHandle; }

	void SetVsync(bool enabled)
	{
		glfwSwapInterval(enabled ? 1 : 0);
	}

	void initGlad()
	{
		if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
		{
			std::cout << "Failed to initialize GLAD" << std::endl;
			return;
		}
	}

	// Glfw window
private:
	std::shared_ptr<Application> m_app;
	GLFWwindow* m_WindowHandle = nullptr;
	bool m_Running = true;
	std::vector<std::shared_ptr<Layer>> m_LayerStack;
	std::vector<std::shared_ptr<Shader>> m_shaders;
	std::shared_ptr<Texture::Texture2D> m_Icon;
};

#endif // APPPLICATION_H