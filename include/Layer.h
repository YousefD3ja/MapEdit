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
	Camera::Camera mapCamera;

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

	std::vector<std::shared_ptr<DatasetData>> m_datasets;
	DataExtent m_Envelope;
	double m_Scale = 1.0f;
	std::string DatasetPath;
	std::string currentPath;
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

	void LoadDataset(std::string DatasetPath, uint32_t OpenFlags)
	{
		GDALAllRegister();
		for (auto& dataset : m_datasets)
		{
			if (dataset->Dataset->GetDescription() == DatasetPath) return;
		}

		GDALDataset* tempDataset = (GDALDataset*)GDALOpenEx(DatasetPath.c_str(), OpenFlags, NULL, NULL, NULL);
		
		if(tempDataset == nullptr)
		{
			std::cerr << "Failed to open dataset: " << DatasetPath << std::endl;
			return;
		}
		m_datasets.emplace_back(std::make_shared<DatasetData>(DatasetData{ std::shared_ptr<GDALDataset>(tempDataset) }));
	}

	void UnloadDataset(std::shared_ptr<DatasetData> Dataset)
	{
		for (auto it = m_datasets.begin(); it != m_datasets.end();)
		{
			if (*it == Dataset) it = m_datasets.erase(it);
			else ++it;
		}
	}

	void InitGlobalExtent()
	{
		/*bool first = true;
		for (auto& dataset : m_datasets)
		{
			if (first)
			{
				dataset->Dataset->GetExtent(&m_Envelope.m_Envelope);
				first = false;
			}
			else {
				OGREnvelope3D tempEnvelope;
				dataset->Dataset->GetExtent(&tempEnvelope);
				m_Envelope.m_Envelope.Merge(tempEnvelope);
			}
		}
		m_Envelope.m_CenterX = (m_Envelope.m_Envelope.MinX + m_Envelope.m_Envelope.MaxX) / 2.0;
		m_Envelope.m_CenterY = (m_Envelope.m_Envelope.MinY + m_Envelope.m_Envelope.MaxY) / 2.0;
		m_Envelope.m_CenterZ = (m_Envelope.m_Envelope.MinZ + m_Envelope.m_Envelope.MaxZ) / 2.0;

		double width = m_Envelope.m_Envelope.MaxX - m_Envelope.m_Envelope.MinX;
		double height = m_Envelope.m_Envelope.MaxY - m_Envelope.m_Envelope.MinY;

		double maxDim = std::max(width, height);
		if (maxDim == 0) maxDim = 1.0;
		m_Envelope.m_Scale = 2.0 / maxDim;*/
	}

	// Takes the GDALDataset discreption as input
	void LoadDatasetLayers(std::string DatasetName)
	{
		for(auto& dataset : m_datasets)
		{
			if (dataset->Dataset->GetDescription() == DatasetName)
			{
				LoadLayers(dataset);
				return;
			}
		}
	}

	// Takes the GDALDataset discreption as input 
	// or the name of the dataset (aka the file name)
	void LoadDatasetLayersEx(std::string DatasetName)
	{
		for (auto& dataset : m_datasets)
		{
			if (dataset->Dataset->GetDescription() == DatasetName || dataset->DatasetName == DatasetName)
			{
				LoadLayers(dataset);
				return;
			}
		}
	}

	void LoadAllLayers()
	{
		for (auto& dataset : m_datasets)
		{
			LoadLayers(dataset);
		}
	}

	void LoadLayers(std::shared_ptr<DatasetData> dataset)
	{
		dataset->Layers.clear();
		GDALAllRegister();
		for (int i = 0; i < dataset->Dataset->GetLayerCount(); i++)
		{
			OGRLayer* tempLayer = dataset->Dataset->GetLayer(i);
			if(tempLayer == nullptr)
			{
				std::cerr << "Failed to get layer index: " << i << " from dataset: " << dataset->Dataset->GetDescription() << std::endl;
				continue;
			}
			dataset->Layers.emplace_back(std::make_shared<LayerData>(tempLayer, glm::vec4(1.0f), true));
			auto& layerPtr = dataset->Layers.back();
			if (layerPtr && layerPtr->m_Layer)
			{
				FeatureUtils::TransformToWGS84(layerPtr);
				layerPtr->m_Layer->ResetReading();
				for (int fi = 0; fi < layerPtr->m_Layer->GetFeatureCount(); ++fi)
				{
					OGRFeature* raw = layerPtr->m_Layer->GetFeature(fi); // caller owns this pointer
					if (!raw) continue;

					// Clone so we have our own copy we can keep stored safely
					OGRFeature* clone = raw->Clone();
					if (clone && clone->GetGeometryRef())
					{
						layerPtr->m_features.emplace_back(clone->GetGeometryRef()->getGeometryType(), clone);
					}
					else
					{
						// cleanup clone if invalid
						if (clone) OGRFeature::DestroyFeature(clone);
					}

					// Destroy the temporary feature returned by GetFeature
					OGRFeature::DestroyFeature(raw);
				}
			}
		}
		for(auto& layer : dataset->Layers)
		{
			std::cout << "Calling FeatureUtils::ExtractVertices for layer: "
				<< (layer && layer->m_Layer ? layer->m_Layer->GetName() : "null")
				<< std::endl;
			FeatureUtils::ExtractVertices(layer, m_Envelope);
			layer->m_VAO.Bind();
			layer->m_VBO.SetBufferData(layer->m_ProjVertices.data(), layer->m_ProjVertices.size() * sizeof(float));
			layer->m_VAO.LinkAttrib(layer->m_VBO, 0, 3, GL_FLOAT, sizeof(float) * 3, (void*)0);
			layer->m_EBO.SetBufferData(layer->m_ProjIndecies.data(), layer->m_ProjIndecies.size() * sizeof(unsigned int));
			layer->m_VAO.Unbind();
			layer->m_VBO.Unbind();
			layer->m_EBO.Unbind();
			std::cout << "Loaded layer: " << layer->m_Layer->GetName()
				<< " from dataset: " << dataset->Dataset->GetDescription() << std::endl;
			std::cout << "Loaded layer: " << layer->m_Layer->GetName() << " from dataset: " << dataset->Dataset->GetDescription() << std::endl;
		}
	}

	OGRLayer* GetLayer(std::string DatasetName, std::string LayerName)
	{
		for (auto& Dataset : m_datasets)
		{
			if (Dataset->Dataset->GetDescription() == DatasetName)
			{
				//std::cout << "Dataset found: " << DatasetName << std::endl;
				for (auto& layerdata : Dataset->Layers)
				{
					if (layerdata->m_Layer->GetName() == LayerName)
					{
						//std::cout << "Layer found: " << LayerName << std::endl;
						return layerdata->m_Layer;
					}
				}
				std::cerr << "Layer not found in dataset: " << LayerName << std::endl;
				return nullptr;
			}
		}
		std::cerr << "Dataset not found: " << DatasetName << std::endl;
		return nullptr;
	}

	DataExtent& GetGlobalExtent()
	{
		return m_Envelope;
	}

	std::vector<std::shared_ptr<DatasetData>>& getDatasetList()
	{
		return m_datasets;
	}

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