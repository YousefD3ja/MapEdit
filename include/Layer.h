#ifndef LAYER_H
#define LAYER_H

#include <string>
#include <vector>
#include <memory>
#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>
#include "imgui_internal.h"
#include "Renderer/Renderer.h"
#include "buffer.h"
#include "texture.h"
#include "gdal_vector_cpp.h"
#include "glm/glm.hpp"
#include "Utils/Strings.h"
#include "Camera.h"
#include "ImGuiFileDialog/ImGuiFileDialog.h"


class Application;
class Layer;
class Renderer;
class ContentLayer;
class InfoLayer;
class MapLayer;

class Layer
{
public:
	struct Info
	{
		std::string Name= "None";
	} info;

	Layer()
	{
		app = nullptr;
		p_Name = "Layer";
		info.Name = "Layer";
	}

	Layer(Application* application)
	{
		app = application;
		p_Name = "Layer";
		info.Name = "Layer";
	}

	virtual ~Layer() = default;

	virtual void OnAttach();
	virtual void OnDetach();

	virtual void OnUpdate(bool& IsValid);
	virtual void OnUIRender();

	void* GetInfoStruct()
	{
		return &info;
	}
	std::string p_Name = "Layer";
	bool is_open = true;
	size_t pID = 0;
	ImVec4 p_clear_color = { 0.45f, 0.55f, 0.60f, 1.00f };
	Application* app = nullptr;
	
private:
};

class MapLayer : public Layer
{
public:
	ImVec2 MousePos;
	ImVec2 WindowPos;
	ImVec2 WindowSize;
	ImVec2 MouseDelta;
	DataExtent m_Envelope;
	Camera::Camera mapCamera;
	std::string DatasetPath;
	std::string currentPath;
	std::vector<std::shared_ptr<DatasetData>> m_datasets;

public:

	struct Info
	{
		std::string Name = "None";
		ImVec4 Color = { 0,0,0,0 };
	};

	Info info;

	MapLayer(Application* application, std::string name, size_t id)
	{
		app = application;
		info.Name = name;
		info.Color = { 0.45f, 0.55f, 0.60f, 1.00f };
		p_Name = name;
		pID = id;
	}
	MapLayer()
	{
		info.Name = "NULL";
		info.Color = { 0.45f, 0.55f, 0.60f, 1.00f };
		p_Name = "NULL";
		pID = 0;
	}

	virtual ~MapLayer() = default;
	virtual void OnUIRender() override;
	virtual void OnUpdate(bool& IsValid) override;
	virtual void OnAttach() override;
	virtual void OnDetach() override {};


	



	void SetClearColorVar(const ImVec4& color) { p_clear_color = color; }
	Info* GetInfoStruct()
	{
		std::cout << "SceneLayer Info: Name = " << info.Name << ", Color = (" << info.Color.x << ", " << info.Color.y << ", " << info.Color.z << ", " << info.Color.w << ")" << std::endl;
		return &info;
	}
	std::string p_Name = "Map";
	std::string tempName;
	//ImVec4 p_clear_color = { 0.45f, 0.55f, 0.60f, 1.00f };
	ImVec4 p_clear_color = { 0.00f, 0.00f, 0.00f, 1.00f };
	Renderer renderer;
private:
	FBO Scene;

};

class ContentLayer : public Layer
{
	// public variables
public:
	// private variables
	ImVec2 Coords;
private:
	unsigned int ActiveLayerPid = -1;
	//std::vector<std::shared_ptr<GDALDataset>> m_datasets;
	//std::vector<std::shared_ptr<GDALDataset::Layers>> m_Layers; // Layers per Dataset
	// functions
public:
	ContentLayer(Application* application, std::string name, size_t id)
	{
		app = application;
		p_Name = name;
		pID = id;
	}
	ContentLayer()
	{
		p_Name = "NULL";
		pID = 0;
	}

	virtual void OnUIRender() override;
	virtual void OnUpdate(bool& IsValid) override;
	virtual void OnAttach() override;
	virtual void OnDetach() override {};

};

class InfoLayer : public Layer
{
public:
	InfoLayer(Application* application, std::string name, size_t id)
	{
		app = application;
		p_Name = name;
		pID = id;
	}
	InfoLayer()
	{
		p_Name = "NULL";
		pID = 0;
	}

	virtual void OnUIRender() override;
	virtual void OnUpdate(bool& IsValid) override;
	virtual void OnAttach() override;
	virtual void OnDetach() override {};

	void OpenDataset(std::string filePath)
	{
		//GDALAllRegister();
		FilePath = filePath;
		//poDataset = (GDALDataset*)GDALOpen(filePath.c_str(), GA_Update); // apparently intended only for rasters
		poDataset = (GDALDataset*)GDALOpenEx(filePath.c_str(), GDAL_OF_VECTOR, NULL, NULL, NULL);
		if (poDataset == nullptr)
		{
			std::cerr << "Failed to open dataset: " << filePath << std::endl;
			return;
		}
		std::cout << "Dataset opened successfully: " << filePath << std::endl;
	}

	void PrintLayerNumber() const
	{
		if (poDataset == nullptr)
		{
			std::cerr << "No dataset loaded!" << std::endl;
			return;
		}
		std::cout << "Number of layers in dataset: " << poDataset->GetLayerCount() << std::endl;
	}

	OGRLayer* GetLayer(std::string name)
	{
		if (poDataset == nullptr)
		{
			std::cerr << "No dataset loaded!" << std::endl;
			return nullptr;
		}
		poLayer = poDataset->GetLayerByName(name.c_str());
		if (poLayer == nullptr)
		{
			std::cerr << "Failed to get layer: " << name << std::endl;
			return nullptr;
		}
		std::cout << "Layer retrieved successfully: " << name << std::endl;
		return poLayer;
	}


public:
	char* Filebuffer = new char[256];
	char* Layerbuffer = new char[256];
	std::string FilePath = "None";
	GDALDataset* poDataset = nullptr;
	OGRLayer* poLayer = nullptr;
private:

};

class SceneLayer : public Layer
{
public:

	struct Info
	{
		std::string Name = "None";
		ImVec4 Color = {0,0,0,0};
	};

	Info info;

	SceneLayer(Application* application, std::string name, size_t id)
	{
		app = application;
		info.Name = name;
		info.Color = { 0.45f, 0.55f, 0.60f, 1.00f };
		p_Name = name;
		pID = id;
	}
	SceneLayer()
	{
		info.Name = "NULL";
		info.Color = { 0.45f, 0.55f, 0.60f, 1.00f };
		p_Name = "NULL";
		pID = 0;
	}

	virtual ~SceneLayer() = default;
	virtual void OnUIRender() override;
	virtual void OnUpdate(bool& IsValid) override;
	virtual void OnAttach() override;
	virtual void OnDetach() override {};

	void SetClearColorVar(const ImVec4& color) { p_clear_color = color; }
	Info* GetInfoStruct()
	{
		std::cout << "SceneLayer Info: Name = " << info.Name << ", Color = (" << info.Color.x << ", " << info.Color.y << ", " << info.Color.z << ", " << info.Color.w << ")" << std::endl;
		return &info;
	}
	std::string p_Name = "Scene";
	ImVec4 p_clear_color = { 0.45f, 0.55f, 0.60f, 1.00f };
private:
	FBO Scene;

};
class MainLayer : public Layer
{
public:
	virtual ~MainLayer() = default;
	virtual void OnUIRender() override;
	virtual void OnUpdate(bool& IsValid) override;
	virtual void OnAttach() override {};
	virtual void OnDetach() override {};

private:

};




#endif // LAYER_H