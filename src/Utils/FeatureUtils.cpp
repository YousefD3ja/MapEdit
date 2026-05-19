#include "Utils/FeatureUtils.h"
#include "Layer.h"

void FeatureUtils::ProjectToOrth(std::shared_ptr<LayerData> _Layer)
{
	// Get Source SRS of the OGRLayer
	const OGRSpatialReference* sourceSRS = _Layer->m_Layer->GetSpatialRef();

	// Target SRS
	OGRSpatialReference targetSRS;

	// Define the target SRS
	targetSRS.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
	targetSRS.SetProjCS("Orthographic_Projection");
	//targetSRS.SetOrthographic(0.0, 0.0, 0.0, 0.0); // Centered at (0, 0) with no rotation
	targetSRS.SetWellKnownGeogCS("WGS84"); // Use WGS84 as the geographic coordinate system

	// Create Coordinate Transformation
	OGRCoordinateTransformation* coordTransform = OGRCreateCoordinateTransformation(sourceSRS, &targetSRS);
	if (!coordTransform)
	{
		std::cerr << "Failed to create coordinate transformation." << std::endl;
	}
	else
	{
		_Layer->coordTransform = coordTransform;
	}
}

void FeatureUtils::TransformToWGS84(std::shared_ptr<LayerData>& _Layer)
{
	// Get Source SRS of the OGRLayer
	const OGRSpatialReference* sourceSRS = _Layer->m_Layer->GetSpatialRef();

	// Target SRS
	OGRSpatialReference targetSRS;

	// Define the target SRS
	targetSRS.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
	//targetSRS.SetProjCS("UTM");
	//targetSRS.SetOrthographic(0.0, 0.0, 0.0, 0.0); // Centered at (0, 0) with no rotation
	targetSRS.SetWellKnownGeogCS("WGS84"); // Use WGS84 as the geographic coordinate system

	// Create Coordinate Transformation
	OGRCoordinateTransformation* coordTransform = OGRCreateCoordinateTransformation(sourceSRS, &targetSRS);
	if (!coordTransform)
	{
		std::cerr << "Failed to create coordinate transformation." << std::endl;
	}
	else
	{
		_Layer->coordTransform = coordTransform;
	}
}
// Implementation for LoadDataset and UnloadDataset can be added here

void FeatureUtils::LoadDataset(std::shared_ptr<MapLayer> map, uint32_t OpenFlags)
{
	GDALAllRegister();
	for (auto& dataset : map->m_datasets)
	{
		if (dataset->Dataset->GetDescription() == map->DatasetPath) return;
	}

	GDALDataset* tempDataset = (GDALDataset*)GDALOpenEx(map->DatasetPath.c_str(), OpenFlags, NULL, NULL, NULL);

	if (tempDataset == nullptr)
	{
		std::cerr << "Failed to open dataset: " << map->DatasetPath << std::endl;
		return;
	}
	map->m_datasets.emplace_back(std::make_shared<DatasetData>(DatasetData{ std::shared_ptr<GDALDataset>(tempDataset) }));
}

void FeatureUtils::UnloadDataset(std::shared_ptr<MapLayer> map, std::string& Dataset)
{
	for (auto it = map->m_datasets.begin(); it != map->m_datasets.end();)
	{
		if ((*it)->DatasetName == Dataset) it = map->m_datasets.erase(it);
		else ++it;
	}
}

void FeatureUtils::LoadDatasetLayers(std::shared_ptr<MapLayer> map, std::string _Dataset)
{
	for (auto& dataset : map->m_datasets)
	{
		if (dataset->DatasetName == _Dataset || dataset->Dataset->GetDescription() == _Dataset)
		{
			LoadLayers(map, dataset);
			return;
		}
	}
}

void FeatureUtils::LoadMapDatasets(std::shared_ptr<MapLayer> map)
{
	for (auto& dataset : map->m_datasets)
	{
		LoadLayers(map, dataset);
	}
}

void FeatureUtils::LoadLayers(std::shared_ptr<MapLayer> map, std::shared_ptr<DatasetData> dataset)
{
	dataset->Layers.clear();
	GDALAllRegister();
	for (int i = 0; i < dataset->Dataset->GetLayerCount(); i++)
	{
		OGRLayer* tempLayer = dataset->Dataset->GetLayer(i);
		if (tempLayer == nullptr)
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
	for (auto& layer : dataset->Layers)
	{
		std::cout << "Calling FeatureUtils::ExtractVertices for layer: "
			<< (layer && layer->m_Layer ? layer->m_Layer->GetName() : "null")
			<< std::endl;
		FeatureUtils::ExtractVertices(layer, map->m_Envelope);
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

OGRLayer* FeatureUtils::GetLayerByName(std::shared_ptr<MapLayer> map, std::shared_ptr<DatasetData> _Dataset, const std::string& layerName)
{
	for (auto& Dataset : map->m_datasets)
	{
		if (Dataset->Dataset->GetDescription() == _Dataset->DatasetName)
		{
			//std::cout << "Dataset found: " << DatasetName << std::endl;
			for (auto& layerdata : Dataset->Layers)
			{
				if (layerdata->m_Layer->GetName() == layerName)
				{
					//std::cout << "Layer found: " << LayerName << std::endl;
					return layerdata->m_Layer;
				}
			}
			std::cerr << "Layer not found in dataset: " << layerName << std::endl;
			return nullptr;
		}
	}
	std::cerr << "Dataset not found: " << _Dataset->DatasetName << std::endl;
	return nullptr;
}


















// Implementation for extracting line vertices

void FeatureUtils::GetPointLayerVerticesEx(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, FeatureData& _FeatureData, DataExtent& extent)
{
	/*if (_LayerData->m_ProjVertices.size() > 0)
	{
		_LayerData->m_ProjVertices.clear();
		_LayerData->m_vertices.clear();
		_LayerData->m_vertexBufferData.clear();
	}*/
	// Implementation for extracting point vertices

	std::vector<glm::vec3> tempPoints;
	std::vector<float> tempProjPoints;
	OGRFeature* feature = _FeatureData.m_Feature;
	OGRPoint* point = feature->GetGeometryRef()->toPoint();
	point->transform(_LayerData->coordTransform);
	if (!point) return;
	// Extract point geometry and store vertices
	tempPoints.emplace_back(point->getX(), point->getY(), point->getZ());
	/*tempProjPoints.emplace_back(
		((float)((point->getX() + 180) / 360) * 2) - 1 ,
		((float)((point->getY() + 180) / 360) * 2) - 1,
		((float)((point->getZ() + 180) / 360) * 2) - 1);*/
	tempProjPoints.emplace_back(((float)((point->getX()))));
	tempProjPoints.emplace_back(((float)((point->getY()))));
	tempProjPoints.emplace_back(((float)((point->getZ()))));
	//tempProjPoints.emplace_back(std::numeric_limits<float>::max());

	std::lock_guard<std::mutex> lock(_LayerData->m_mutex);
	_LayerData->m_ProjIndecies.push_back(_LayerData->m_ProjIndeciesCount);
	_LayerData->m_ProjIndeciesCount++;
	_LayerData->m_ProjIndecies.push_back(0xffffffff);
	_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), tempPoints.begin(), tempPoints.end());
	_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), tempProjPoints.begin(), tempProjPoints.end());
	if (!_LayerData->m_vertexBufferData.empty()) [[likely]]
	{
		_LayerData->m_vertexBufferData.emplace_back(
			_LayerData->m_vertexBufferData.back().Index +
			_LayerData->m_vertexBufferData.back().VertexCount,
			tempPoints.size(), geomType);
	}
	else [[unlikely]]
	{
		_LayerData->m_vertexBufferData.push_back({ 0, tempPoints.size(), geomType });
	}
}

void FeatureUtils::GetPointLayerVertices(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, size_t FeatureIndex, DataExtent& extent)
{
	/*if (_LayerData->m_ProjVertices.size() > 0)
	{
		_LayerData->m_ProjVertices.clear();
		_LayerData->m_vertices.clear();
		_LayerData->m_vertexBufferData.clear();
	}*/
	// Implementation for extracting point vertices

	std::vector<glm::vec3> tempPoints;
	std::vector<float> tempProjPoints;
	OGRFeature* feature = _LayerData->m_features.at(FeatureIndex).m_Feature;
	OGRPoint* point = feature->GetGeometryRef()->toPoint();
	point->transform(_LayerData->coordTransform);
	if (!point) return;
	// Extract point geometry and store vertices
	tempPoints.emplace_back(point->getX(), point->getY(), point->getZ());
	/*tempProjPoints.emplace_back(
		((float)((point->getX() + 180) / 360) * 2) - 1 , 
		((float)((point->getY() + 180) / 360) * 2) - 1,
		((float)((point->getZ() + 180) / 360) * 2) - 1);*/
	tempProjPoints.emplace_back(((float)((point->getX()))));
	tempProjPoints.emplace_back(((float)((point->getY()))));
	tempProjPoints.emplace_back(((float)((point->getZ()))));
	//tempProjPoints.emplace_back(std::numeric_limits<float>::max());

	std::lock_guard<std::mutex> lock(_LayerData->m_mutex);
	_LayerData->m_ProjIndecies.push_back(_LayerData->m_ProjIndeciesCount);
	_LayerData->m_ProjIndeciesCount++;
	_LayerData->m_ProjIndecies.push_back(0xffffffff);
	_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), tempPoints.begin(), tempPoints.end());
	_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), tempProjPoints.begin(), tempProjPoints.end());
	if (!_LayerData->m_vertexBufferData.empty()) [[likely]]
	{
		_LayerData->m_vertexBufferData.emplace_back(
			_LayerData->m_vertexBufferData.back().Index +
			_LayerData->m_vertexBufferData.back().VertexCount,
			tempPoints.size(), geomType);
	}
	else [[unlikely]]
	{
		_LayerData->m_vertexBufferData.push_back({ 0, tempPoints.size(), geomType });
	}
}

void FeatureUtils::GetLineLayerVerticesEx(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, FeatureData& _FeatureData, DataExtent& extent)
{
	/*if (_LayerData->m_ProjVertices.size() > 0)
	{
		_LayerData->m_ProjVertices.clear();
		_LayerData->m_vertices.clear();
		_LayerData->m_vertexBufferData.clear();
	}*/
	std::vector<glm::vec3> tempLine;
	std::vector<float> tempProjLine;
	std::vector<unsigned int> indecies;
	// Implementation for extracting line vertices
	OGRLineString* line = _FeatureData.m_Feature->GetGeometryRef()->toLineString();
	if (!line) return;
	line->transform(_LayerData->coordTransform);
	for (int j = 0; j < line->getNumPoints(); j++)
	{
		// Extract line geometry and store vertices
		tempLine.emplace_back(line->getX(j), line->getY(j), line->getZ(j));
		/*tempProjLine.emplace_back(
			((float)((line->getX(j) + 180) / 360) * 2) - 1,
			((float)((line->getY(j) + 180) / 360) * 2) - 1,
			((float)((line->getZ(j) + 180) / 360) * 2) - 1);*/
		tempProjLine.emplace_back(((float)((line->getX(j)))));
		tempProjLine.emplace_back(((float)((line->getY(j)))));
		tempProjLine.emplace_back(((float)((line->getZ(j)))));
		indecies.push_back(j);
	}
	indecies.push_back(0xffffffff);
	//tempProjLine.emplace_back(std::numeric_limits<float>::max());
	std::lock_guard<std::mutex> lock(_LayerData->m_mutex);
	_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), tempLine.begin(), tempLine.end());
	_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), tempProjLine.begin(), tempProjLine.end());
	for (auto index : indecies)
	{
		if (index != 0xffffffff)
			_LayerData->m_ProjIndecies.emplace_back(index + _LayerData->m_ProjIndeciesCount);
		else
			_LayerData->m_ProjIndecies.emplace_back(index);
	}
	_LayerData->m_ProjIndeciesCount += indecies.size() - 1;
	if (!_LayerData->m_vertexBufferData.empty()) [[likely]]
	{
		_LayerData->m_vertexBufferData.emplace_back(
			_LayerData->m_vertexBufferData.back().Index +
			_LayerData->m_vertexBufferData.back().VertexCount,
			tempLine.size()+1, geomType);
	}
	else [[unlikely]]
	{
		_LayerData->m_vertexBufferData.push_back({ 0, tempLine.size(), geomType });
	}
}

void FeatureUtils::GetLineLayerVertices(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, size_t FeatureIndex, DataExtent& extent)
{
	/*if (_LayerData->m_ProjVertices.size() > 0)
	{
		_LayerData->m_ProjVertices.clear();
		_LayerData->m_vertices.clear();
		_LayerData->m_vertexBufferData.clear();
	}*/
	std::vector<glm::vec3> tempLine;
	std::vector<float> tempProjLine;
	std::vector<unsigned int> indecies;
	// Implementation for extracting line vertices
	OGRLineString* line = _LayerData->m_features.at(FeatureIndex).m_Feature->GetGeometryRef()->toLineString();
	if (!line) return;
	line->transform(_LayerData->coordTransform);
	for (int j = 0; j < line->getNumPoints(); j++)
	{
		// Extract line geometry and store vertices
		tempLine.emplace_back(line->getX(j), line->getY(j), line->getZ(j));
		/*tempProjLine.emplace_back(
			((float)((line->getX(j) + 180) / 360) * 2) - 1,
			((float)((line->getY(j) + 180) / 360) * 2) - 1,
			((float)((line->getZ(j) + 180) / 360) * 2) - 1);*/
		tempProjLine.emplace_back(((float)((line->getX(j) + 180) / 360) * 2) - 1);
		tempProjLine.emplace_back(((float)((line->getY(j) + 180) / 360) * 2) - 1);
		tempProjLine.emplace_back(((float)((line->getZ(j) + 180) / 360) * 2) - 1);
		indecies.push_back(j);
	}
	indecies.push_back(0xffffffff);
	//tempProjLine.emplace_back(std::numeric_limits<float>::max());
	std::lock_guard<std::mutex> lock(_LayerData->m_mutex);
	_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), tempLine.begin(), tempLine.end());
	_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), tempProjLine.begin(), tempProjLine.end());
	
	for (auto index : indecies)
	{
		if (index != 0xffffffff)
			_LayerData->m_ProjIndecies.emplace_back(index + _LayerData->m_ProjIndeciesCount);
		else
			_LayerData->m_ProjIndecies.emplace_back(index);
	}
	_LayerData->m_ProjIndeciesCount += indecies.size();
	
	if (!_LayerData->m_vertexBufferData.empty()) [[likely]]
	{
		_LayerData->m_vertexBufferData.emplace_back(
			_LayerData->m_vertexBufferData.back().Index +
			_LayerData->m_vertexBufferData.back().VertexCount,
			tempLine.size()+1, geomType);
	}
	else [[unlikely]]
	{
		_LayerData->m_vertexBufferData.push_back({ 0, tempLine.size(), geomType });
	}
}

void FeatureUtils::GetPolygonLayerVerticesEx(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, FeatureData& _FeatureData, DataExtent& extent)
{
	/*if (_LayerData->m_ProjVertices.size() > 0)
	{
		_LayerData->m_ProjVertices.clear();
		_LayerData->m_vertices.clear();
		_LayerData->m_vertexBufferData.clear();
	}*/
	// Implementation for extracting polygon vertices
	OGRFeature* feature = _FeatureData.m_Feature;
	OGRPolygon* polygon = feature->GetGeometryRef()->toPolygon();
	if (!polygon) return;

	OGRLinearRing* exteriorRing = polygon->getExteriorRing();
	if (!exteriorRing) return;
	exteriorRing->transform(_LayerData->coordTransform);
	std::vector<glm::vec3> tempPolygon;
	std::vector<float> tempProjPolygon;
	std::vector<unsigned int> indecies;
	for (int j = 0; j < exteriorRing->getNumPoints(); j++)
	{
		// Extract polygon geometry and store vertices
		tempPolygon.emplace_back(exteriorRing->getX(j), exteriorRing->getY(j), exteriorRing->getZ(j));
		/*tempProjPolygon.emplace_back(
			((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1,
			((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1,
			((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1);*/
		tempProjPolygon.emplace_back(((float)((exteriorRing->getX(j)))));
		tempProjPolygon.emplace_back(((float)((exteriorRing->getY(j)))));
		tempProjPolygon.emplace_back(((float)((exteriorRing->getZ(j)))));
		indecies.push_back(j);
	}
	indecies.push_back(0xffffffff);
	//tempProjPolygon.emplace_back(std::numeric_limits<float>::max());
	std::lock_guard<std::mutex> lock(_LayerData->m_mutex);
	//_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), tempPolygon.begin(), tempPolygon.end());
	_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), tempPolygon.begin(), tempPolygon.end());
	_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), tempProjPolygon.begin(), tempProjPolygon.end());
	//_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), tempProjPolygon.begin(), tempProjPolygon.end());
	
	for (auto index : indecies)
	{
		if (index != 0xffffffff)
			_LayerData->m_ProjIndecies.emplace_back(index + _LayerData->m_ProjIndeciesCount);
		else
			_LayerData->m_ProjIndecies.emplace_back(index);
	}
	_LayerData->m_ProjIndeciesCount += indecies.size() - 1;
	if (!_LayerData->m_vertexBufferData.empty()) [[likely]]
	{
		_LayerData->m_vertexBufferData.emplace_back(
			_LayerData->m_vertexBufferData.back().Index +
			_LayerData->m_vertexBufferData.back().VertexCount,
			tempPolygon.size(), geomType);
	}
	else [[unlikely]]
	{
		_LayerData->m_vertexBufferData.push_back({ 0, tempPolygon.size(), geomType });
	}
}

void FeatureUtils::GetPolygonLayerVertices(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, size_t FeatureIndex, DataExtent& extent)
{
	/*if (_LayerData->m_ProjVertices.size() > 0)
	{
		_LayerData->m_ProjVertices.clear();
		_LayerData->m_vertices.clear();
		_LayerData->m_vertexBufferData.clear();
	}*/
	// Implementation for extracting polygon vertices
	OGRFeature* feature = _LayerData->m_features.at(FeatureIndex).m_Feature;
	OGRPolygon* polygon = feature->GetGeometryRef()->toPolygon();
	if (!polygon) return;

	OGRLinearRing* exteriorRing = polygon->getExteriorRing();
	if (!exteriorRing) return;
	exteriorRing->transform(_LayerData->coordTransform);
	std::vector<glm::vec3> tempPolygon;
	std::vector<float> tempProjPolygon;
	std::vector<unsigned int> indecies;
	for (int j = 0; j < exteriorRing->getNumPoints(); j++)
	{
		// Extract polygon geometry and store vertices
		tempPolygon.emplace_back(exteriorRing->getX(j), exteriorRing->getY(j), exteriorRing->getZ(j));
		/*tempProjPolygon.emplace_back(
			((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1,
			((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1,
			((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1);*/
		tempProjPolygon.emplace_back(((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1);
		tempProjPolygon.emplace_back(((float)((exteriorRing->getY(j) + 180) / 360) * 2) - 1);
		tempProjPolygon.emplace_back(((float)((exteriorRing->getZ(j) + 180) / 360) * 2) - 1);
		indecies.push_back(j);
	}
	indecies.push_back(0xffffffff);
	//tempProjPolygon.emplace_back(std::numeric_limits<float>::max());
	std::lock_guard<std::mutex> lock(_LayerData->m_mutex);
	//_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), tempPolygon.begin(), tempPolygon.end());
	_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), tempPolygon.begin(), tempPolygon.end());
	_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), tempProjPolygon.begin(), tempProjPolygon.end());
	//_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), tempProjPolygon.begin(), tempProjPolygon.end());
	for (auto index : indecies)
	{
		if (index != 0xffffffff)
			_LayerData->m_ProjIndecies.emplace_back(index + _LayerData->m_ProjIndeciesCount);
		else
			_LayerData->m_ProjIndecies.emplace_back(index);
	}
	_LayerData->m_ProjIndeciesCount += indecies.size();
	if (!_LayerData->m_vertexBufferData.empty()) [[likely]]
	{
		_LayerData->m_vertexBufferData.emplace_back(
			_LayerData->m_vertexBufferData.back().Index +
			_LayerData->m_vertexBufferData.back().VertexCount,
			tempPolygon.size(), geomType);
	}
	else [[unlikely]]
	{
		_LayerData->m_vertexBufferData.push_back({ 0, tempPolygon.size(), geomType });
	}
}

void FeatureUtils::GetMultiPointLayerVerticesEx(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, FeatureData& _FeatureData, DataExtent& extent)
{
	/*if (_LayerData->m_ProjVertices.size() > 0)
	{
		_LayerData->m_ProjVertices.clear();
		_LayerData->m_vertices.clear();
		_LayerData->m_vertexBufferData.clear();
	}*/
	// Implementation for extracting multi-polygon vertices
	OGRMultiPoint* mpoint = _FeatureData.m_Feature->GetGeometryRef()->toMultiPoint();
	if (!mpoint) return;

	mpoint->transform(_LayerData->coordTransform);
	std::vector<std::vector<glm::vec3>> PointList;
	std::vector<std::vector<float>> PointProjList;
	std::vector<unsigned int> indecies;
	unsigned int FalseIndeciesCount = 0;
	for (int i = 0; i < mpoint->getNumGeometries(); i++)
	{
		std::vector<glm::vec3> tempPoints;
		std::vector<float> tempProjPoints;
		for (int i = 0; i < _LayerData->m_Layer->GetFeatureCount(); i++)
		{
			OGRFeature* feature = _LayerData->m_Layer->GetFeature(i);
			OGRPoint* point = feature->GetGeometryRef()->toPoint();
			if (!point) return;
			// Extract point geometry and store vertices
			tempPoints.emplace_back(point->getX(), point->getY(), point->getZ());
			/*tempProjPoints.emplace_back(
				((float)((point->getX() + 180) / 360) * 2) - 1,
				((float)((point->getX() + 180) / 360) * 2) - 1,
				((float)((point->getX() + 180) / 360) * 2) - 1);*/
			tempProjPoints.emplace_back(((float)((point->getX()))));
			tempProjPoints.emplace_back(((float)((point->getY()))));
			tempProjPoints.emplace_back(((float)((point->getZ()))));
			indecies.push_back(i);
			indecies.push_back(0xffffffff);
			FalseIndeciesCount++;
			//tempProjPoints.emplace_back(std::numeric_limits<float>::max());
		}
		PointList.emplace_back(tempPoints);
		PointProjList.emplace_back(tempProjPoints);
	}

	std::lock_guard<std::mutex> lock(_LayerData->m_mutex);
	for (auto index : indecies)
	{
		if(index != 0xffffffff)
			_LayerData->m_ProjIndecies.emplace_back(index + _LayerData->m_ProjIndeciesCount);
		else
			_LayerData->m_ProjIndecies.emplace_back(index);
	}
	_LayerData->m_ProjIndeciesCount += indecies.size();
	for (std::vector<glm::vec3>& line : PointList)
	{
		_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), line.begin(), line.end());
		if (!_LayerData->m_vertexBufferData.empty()) [[likely]]
		{
			_LayerData->m_vertexBufferData.emplace_back(
				_LayerData->m_vertexBufferData.back().Index +
				_LayerData->m_vertexBufferData.back().VertexCount,
				line.size(), geomType);
		}
		else [[unlikely]]
		{
			_LayerData->m_vertexBufferData.push_back({ 0, line.size(), geomType });
		}
	}
	for (std::vector<float>& geom : PointProjList)
	{
		_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), geom.begin(), geom.end());
	}
}

void FeatureUtils::GetMultiPointLayerVertices(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, size_t FeatureIndex, DataExtent& extent)
{
	/*if (_LayerData->m_ProjVertices.size() > 0)
	{
		_LayerData->m_ProjVertices.clear();
		_LayerData->m_vertices.clear();
		_LayerData->m_vertexBufferData.clear();
	}*/
	// Implementation for extracting multi-polygon vertices
	OGRMultiPoint* mpoint = _LayerData->m_features.at(FeatureIndex).m_Feature->GetGeometryRef()->toMultiPoint();
	if (!mpoint) return;

	mpoint->transform(_LayerData->coordTransform);
	std::vector<std::vector<glm::vec3>> PointList;
	std::vector<std::vector<float>> PointProjList;
	std::vector<unsigned int> indecies;
	unsigned int FalseIndeciesCount = 0;
	for (int i = 0; i < mpoint->getNumGeometries(); i++)
	{
		std::vector<glm::vec3> tempPoints;
		std::vector<float> tempProjPoints;
		for (int i = 0; i < _LayerData->m_Layer->GetFeatureCount(); i++)
		{
			OGRFeature* feature = _LayerData->m_Layer->GetFeature(i);
			OGRPoint* point = feature->GetGeometryRef()->toPoint();
			if (!point) return;
			// Extract point geometry and store vertices
			tempPoints.emplace_back(point->getX(), point->getY(), point->getZ());
			/*tempProjPoints.emplace_back(
				((float)((point->getX() + 180) / 360) * 2) - 1,
				((float)((point->getX() + 180) / 360) * 2) - 1,
				((float)((point->getX() + 180) / 360) * 2) - 1);*/
			tempProjPoints.emplace_back(((float)((point->getX() + 180) / 360) * 2) - 1);
			tempProjPoints.emplace_back(((float)((point->getY() + 180) / 360) * 2) - 1);
			tempProjPoints.emplace_back(((float)((point->getZ() + 180) / 360) * 2) - 1);
			indecies.push_back(i);
			indecies.push_back(0xffffffff);
			FalseIndeciesCount++;
			//tempProjPoints.emplace_back(std::numeric_limits<float>::max());
		}
		PointList.emplace_back(tempPoints);
		PointProjList.emplace_back(tempProjPoints);
	}

	std::lock_guard<std::mutex> lock(_LayerData->m_mutex);
	for (auto index : indecies)
	{
		if (index != 0xffffffff)
			_LayerData->m_ProjIndecies.emplace_back(index + _LayerData->m_ProjIndeciesCount);
		else
			_LayerData->m_ProjIndecies.emplace_back(index);
	}
	_LayerData->m_ProjIndeciesCount += indecies.size() - FalseIndeciesCount;
	for (std::vector<glm::vec3>& line : PointList)
	{
		_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), line.begin(), line.end());
		if (!_LayerData->m_vertexBufferData.empty()) [[likely]]
		{
			_LayerData->m_vertexBufferData.emplace_back(
				_LayerData->m_vertexBufferData.back().Index +
				_LayerData->m_vertexBufferData.back().VertexCount,
				line.size(), geomType);
		}
		else [[unlikely]]
		{
			_LayerData->m_vertexBufferData.push_back({ 0, line.size(), geomType });
		}
	}
	for (std::vector<float>& geom : PointProjList)
	{
		_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), geom.begin(), geom.end());
	}
}
void FeatureUtils::GetMultiLineLayerVerticesEx(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, FeatureData& _FeatureData, DataExtent& extent)
{
	/*if (_LayerData->m_ProjVertices.size() > 0)
	{
		_LayerData->m_ProjVertices.clear();
		_LayerData->m_vertices.clear();
		_LayerData->m_vertexBufferData.clear();
	}*/
	// Implementation for extracting multi-polygon vertices
	OGRMultiLineString* mline = _FeatureData.m_Feature->GetGeometryRef()->toMultiLineString();
	if (!mline) return;

	mline->transform(_LayerData->coordTransform);
	std::vector<std::vector<glm::vec3>> LineList;
	std::vector<std::vector<float>> LineProjList;
	std::vector<unsigned int> indecies;
	unsigned int FalseIndeciesCount = 0;
	for (int i = 0; i < mline->getNumGeometries(); i++)
	{
		OGRFeature* feature = _LayerData->m_Layer->GetFeature(i);
		OGRLineString* line = feature->GetGeometryRef()->toLineString();
		if (!line) continue;

		std::vector<glm::vec3> tempLine;
		std::vector<float> tempProjLine;
		for (int j = 0; j < line->getNumPoints(); j++)
		{
			// Extract line geometry and store vertices
			tempLine.emplace_back(line->getX(j), line->getY(j), line->getZ(j));
			/*tempProjLine.emplace_back(
				((float)((line->getX(j) + 180) / 360) * 2) - 1,
				((float)((line->getX(j) + 180) / 360) * 2) - 1,
				((float)((line->getX(j) + 180) / 360) * 2) - 1);*/
			tempProjLine.emplace_back(((float)((line->getX(j)))));
			tempProjLine.emplace_back(((float)((line->getY(j)))));
			tempProjLine.emplace_back(((float)((line->getZ(j)))));
			indecies.push_back(i);
		}
		indecies.push_back(0xffffffff);
		FalseIndeciesCount++;
		//tempProjLine.emplace_back(std::numeric_limits<float>::max());
		LineList.emplace_back(tempLine);
		LineProjList.emplace_back(tempProjLine);
	}

	std::lock_guard<std::mutex> lock(_LayerData->m_mutex);
	for (auto index : indecies)
	{
		if (index != 0xffffffff)
			_LayerData->m_ProjIndecies.emplace_back(index + _LayerData->m_ProjIndeciesCount);
		else
			_LayerData->m_ProjIndecies.emplace_back(index);
	}
	_LayerData->m_ProjIndeciesCount += indecies.size() - FalseIndeciesCount;
	for (std::vector<glm::vec3>& line : LineList)
	{
		_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), line.begin(), line.end());
		if (!_LayerData->m_vertexBufferData.empty()) [[likely]]
		{
			_LayerData->m_vertexBufferData.emplace_back(
				_LayerData->m_vertexBufferData.back().Index +
				_LayerData->m_vertexBufferData.back().VertexCount,
				line.size(), geomType);
		}
		else [[unlikely]]
		{
			_LayerData->m_vertexBufferData.push_back({ 0, line.size(), geomType });
		}
	}
	for (std::vector<float>& gemo : LineProjList)
	{
		_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), gemo.begin(), gemo.end());
	}
}

void FeatureUtils::GetMultiLineLayerVertices(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, size_t FeatureIndex, DataExtent& extent)
{
	/*if (_LayerData->m_ProjVertices.size() > 0)
	{
		_LayerData->m_ProjVertices.clear();
		_LayerData->m_vertices.clear();
		_LayerData->m_vertexBufferData.clear();
	}*/
	// Implementation for extracting multi-polygon vertices
	OGRMultiLineString* mline = _LayerData->m_features.at(FeatureIndex).m_Feature->GetGeometryRef()->toMultiLineString();
	if (!mline) return;

	mline->transform(_LayerData->coordTransform);
	std::vector<std::vector<glm::vec3>> LineList;
	std::vector<std::vector<float>> LineProjList;
	std::vector<unsigned int> indecies;
	for (int i = 0; i < mline->getNumGeometries(); i++)
	{
		OGRFeature* feature = _LayerData->m_Layer->GetFeature(i);
		OGRLineString* line = feature->GetGeometryRef()->toLineString();
		if (!line) continue;

		std::vector<glm::vec3> tempLine;
		std::vector<float> tempProjLine;
		for (int j = 0; j < line->getNumPoints(); j++)
		{
			// Extract line geometry and store vertices
			tempLine.emplace_back(line->getX(j), line->getY(j), line->getZ(j));
			/*tempProjLine.emplace_back(
				((float)((line->getX(j) + 180) / 360) * 2) - 1,
				((float)((line->getX(j) + 180) / 360) * 2) - 1,
				((float)((line->getX(j) + 180) / 360) * 2) - 1);*/
			tempProjLine.emplace_back(((float)((line->getX(j) + 180) / 360) * 2) - 1);
			tempProjLine.emplace_back(((float)((line->getY(j) + 180) / 360) * 2) - 1);
			tempProjLine.emplace_back(((float)((line->getZ(j) + 180) / 360) * 2) - 1);
			indecies.push_back(i);
		}
		indecies.push_back(0xffffffff);
		//tempProjLine.emplace_back(std::numeric_limits<float>::max());
		LineList.emplace_back(tempLine);
		LineProjList.emplace_back(tempProjLine);
	}

	std::lock_guard<std::mutex> lock(_LayerData->m_mutex);
	for (auto index : indecies)
	{
		if (index != 0xffffffff)
			_LayerData->m_ProjIndecies.emplace_back(index + _LayerData->m_ProjIndeciesCount);
		else
			_LayerData->m_ProjIndecies.emplace_back(index);
	}
	_LayerData->m_ProjIndeciesCount += indecies.size();
	for (std::vector<glm::vec3>& line : LineList)
	{
		_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), line.begin(), line.end());
		if (!_LayerData->m_vertexBufferData.empty()) [[likely]]
		{
			_LayerData->m_vertexBufferData.emplace_back(
				_LayerData->m_vertexBufferData.back().Index +
				_LayerData->m_vertexBufferData.back().VertexCount,
				line.size(), geomType);
		}
		else [[unlikely]]
		{
			_LayerData->m_vertexBufferData.push_back({ 0, line.size(), geomType });
		}
	}
	for (std::vector<float>& gemo : LineProjList)
	{
		_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), gemo.begin(), gemo.end());
	}
}
void FeatureUtils::GetMultiPolygonLayerVerticesEx(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, FeatureData& _FeatureData, DataExtent& extent)
{
	/*if (_LayerData->m_ProjVertices.size() > 0)
	{
		_LayerData->m_ProjVertices.clear();
		_LayerData->m_vertices.clear();
		_LayerData->m_vertexBufferData.clear();
	}*/
	// Implementation for extracting multi-polygon vertices
	OGRMultiPolygon* mpolygon = _FeatureData.m_Feature->GetGeometryRef()->toMultiPolygon();
	if (!mpolygon) return;

	std::vector<std::vector<glm::vec3>> RingList;
	std::vector<std::vector<float>> RingProjList;
	std::vector<unsigned int> indecies;
	unsigned int FalseIndeciesCount = 0;
	mpolygon->transform(_LayerData->coordTransform);
	for (int i = 0; i < mpolygon->getNumGeometries(); i++)
	{
		OGRPolygon* polygon = mpolygon->getGeometryRef(i)->toPolygon();
		if (!polygon) continue;
		// Extract polygon geometry and store vertices

		OGRLinearRing* exteriorRing = polygon->getExteriorRing();
		if (!exteriorRing) continue;
		std::vector<glm::vec3> tempPolygon;
		std::vector<float> tempProjPolygon;
		for (int j = 0; j < exteriorRing->getNumPoints(); j++)
		{
			// Extract polygon geometry and store vertices
			tempPolygon.emplace_back(exteriorRing->getX(j), exteriorRing->getY(j), exteriorRing->getZ(j));
			/*tempProjPolygon.emplace_back(
				((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1,
				((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1,
				((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1
			);*/
			tempProjPolygon.emplace_back(((float)((exteriorRing->getX(j)))));
			tempProjPolygon.emplace_back(((float)((exteriorRing->getY(j)))));
			tempProjPolygon.emplace_back(((float)((exteriorRing->getZ(j)))));
			indecies.push_back(i);
		}
		indecies.push_back(0xffffffff);
		FalseIndeciesCount++;
		//tempProjPolygon.emplace_back(std::numeric_limits<float>::max());
		RingList.emplace_back(tempPolygon);
		RingProjList.emplace_back(tempProjPolygon);
	}

	std::lock_guard<std::mutex> lock(_LayerData->m_mutex);
	for (auto index : indecies)
	{
		if (index != 0xffffffff)
			_LayerData->m_ProjIndecies.emplace_back(index + _LayerData->m_ProjIndeciesCount);
		else
			_LayerData->m_ProjIndecies.emplace_back(index);
	}
	_LayerData->m_ProjIndeciesCount += indecies.size() - FalseIndeciesCount;
	for (std::vector<glm::vec3>& ring : RingList)
	{
		_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), ring.begin(), ring.end());
		if (!_LayerData->m_vertexBufferData.empty()) [[likely]]
		{
			_LayerData->m_vertexBufferData.emplace_back(
				_LayerData->m_vertexBufferData.back().Index +
				_LayerData->m_vertexBufferData.back().VertexCount,
				ring.size(), geomType);
		}
		else [[unlikely]]
		{
			_LayerData->m_vertexBufferData.push_back({ 0, ring.size(), geomType });
		}
	}
	for (std::vector<float>& ring : RingProjList)
	{
		_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), ring.begin(), ring.end());
	}
}

void FeatureUtils::GetMultiPolygonLayerVertices(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, size_t FeatureIndex, DataExtent& extent)
{
	/*if (_LayerData->m_ProjVertices.size() > 0)
	{
		_LayerData->m_ProjVertices.clear();
		_LayerData->m_vertices.clear();
		_LayerData->m_vertexBufferData.clear();
	}*/
	// Implementation for extracting multi-polygon vertices
	OGRMultiPolygon* mpolygon = _LayerData->m_features.at(FeatureIndex).m_Feature->GetGeometryRef()->toMultiPolygon();
	if (!mpolygon) return;

	std::vector<std::vector<glm::vec3>> RingList;
	std::vector<std::vector<float>> RingProjList;
	std::vector<unsigned int> indecies;
	mpolygon->transform(_LayerData->coordTransform);
	for (int i = 0; i < mpolygon->getNumGeometries(); i++)
	{
		OGRPolygon* polygon = mpolygon->getGeometryRef(i)->toPolygon();
		if (!polygon) continue;
		// Extract polygon geometry and store vertices

		OGRLinearRing* exteriorRing = polygon->getExteriorRing();
		if (!exteriorRing) continue;
		std::vector<glm::vec3> tempPolygon;
		std::vector<float> tempProjPolygon;
		for (int j = 0; j < exteriorRing->getNumPoints(); j++)
		{
			// Extract polygon geometry and store vertices
			tempPolygon.emplace_back(exteriorRing->getX(j), exteriorRing->getY(j), exteriorRing->getZ(j));
			/*tempProjPolygon.emplace_back(
				((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1,
				((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1,
				((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1
			);*/
			tempProjPolygon.emplace_back(((float)((exteriorRing->getX(j) + 180) / 360) * 2) - 1);
			tempProjPolygon.emplace_back(((float)((exteriorRing->getY(j) + 180) / 360) * 2) - 1);
			tempProjPolygon.emplace_back(((float)((exteriorRing->getZ(j) + 180) / 360) * 2) - 1);
			indecies.push_back(i);
		}
		indecies.push_back(0xffffffff);
		//tempProjPolygon.emplace_back(std::numeric_limits<float>::max());
		RingList.emplace_back(tempPolygon);
		RingProjList.emplace_back(tempProjPolygon);
	}

	std::lock_guard<std::mutex> lock(_LayerData->m_mutex);
	for (auto index : indecies)
	{
		if (index != 0xffffffff)
			_LayerData->m_ProjIndecies.emplace_back(index + _LayerData->m_ProjIndeciesCount);
		else
			_LayerData->m_ProjIndecies.emplace_back(index);
	}
	_LayerData->m_ProjIndeciesCount += indecies.size();
	for (std::vector<glm::vec3>& ring : RingList)
	{
		_LayerData->m_vertices.insert(_LayerData->m_vertices.end(), ring.begin(), ring.end());
		if (!_LayerData->m_vertexBufferData.empty()) [[likely]]
		{
			_LayerData->m_vertexBufferData.emplace_back(
				_LayerData->m_vertexBufferData.back().Index +
				_LayerData->m_vertexBufferData.back().VertexCount,
				ring.size(), geomType);
		}
		else [[unlikely]]
		{
			_LayerData->m_vertexBufferData.push_back({ 0, ring.size(), geomType });
		}
	}
	for (std::vector<float>& ring : RingProjList)
	{
		_LayerData->m_ProjVertices.insert(_LayerData->m_ProjVertices.end(), ring.begin(), ring.end());
	}
}
