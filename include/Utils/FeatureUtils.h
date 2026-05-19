#ifndef FEATUREUTILS_H
#define FEATUREUTILS_H


#include <string>
#include <algorithm>
#include <execution> // Required for execution policies
#include <vector>
#include <memory>
#include "gdal_vector_cpp.h"
#include "glm/glm.hpp"
#include <mutex>
#include <buffer.h>
// Forward declaration to avoid circular include with Layer.h
class MapLayer;

#include "Utils/Strings.h"
#include "glm/gtc/matrix_transform.hpp"


struct VertexBufferData
{
	size_t Index;
	size_t VertexCount;
	OGRwkbGeometryType type;
};

struct FeatureData
{
	OGRFeature* m_Feature = nullptr;
	std::vector<glm::vec3> m_vertices;
	std::vector<VertexBufferData> m_vertexBufferData;
	OGRwkbGeometryType m_GeomType = wkbUnknown;
	FeatureData()
	{
		m_Feature = nullptr;
	}
	FeatureData(OGRwkbGeometryType geomType, OGRFeature* feature) : m_Feature(feature)
	{
		if (m_Feature != nullptr && m_Feature->GetGeometryRef() != nullptr)
		{
			m_GeomType = m_Feature->GetGeometryRef()->getGeometryType();
		}
		else
		{
			m_GeomType = geomType;
		}
	}
};

struct LayerData
{
	OGRLayer* m_Layer = nullptr;
	bool IsActive = false;
	glm::vec4 Color = { 1.0f, 1.0f, 1.0f, 1.0f };
	std::vector<FeatureData> m_features;
	std::vector<glm::vec3> m_vertices;
	std::vector<float> m_ProjVertices;
	std::vector<unsigned int> m_ProjIndecies;
	unsigned int m_ProjIndeciesCount = 0;
	std::vector<VertexBufferData> m_vertexBufferData;
	OGRCoordinateTransformation* coordTransform = nullptr;
	VAO m_VAO;
	VBO m_VBO;
	EBO m_EBO;
	std::mutex m_mutex;
	OGRwkbGeometryType m_GeomType = wkbUnknown;
	LayerData()
	{
		m_Layer = nullptr;
		Color = { 1.0f, 1.0f, 1.0f, 1.0f };
	}

	LayerData(OGRLayer* layer, glm::vec4 color, bool isActive) : m_Layer(layer), Color(color), IsActive(isActive)
	{
		if (m_Layer != nullptr)
		{
			m_GeomType = m_Layer->GetGeomType();
		}
	}
};

struct DatasetData
{
	std::shared_ptr<GDALDataset> Dataset;
	std::string DatasetName;
	std::vector<std::shared_ptr<LayerData>> Layers;

	DatasetData()
	{
		Dataset = nullptr;
		Layers.reserve(10);
	}

	DatasetData(std::shared_ptr<GDALDataset> dataset) : Dataset(dataset)
	{
		DatasetName = Utils::GetFileName(Dataset->GetDescription());
		Layers.reserve(10);
	}
};

struct DataExtent
{
	OGREnvelope3D m_Envelope;
	double m_CenterX = 0.0f, m_CenterY = 0.0f, m_CenterZ = 0.0f;;
	double m_Scale = 1.0f;

	DataExtent()
	{
		m_Envelope.MaxX = 180;
		m_Envelope.MinX = -180;
		m_Envelope.MaxY = 90;
		m_Envelope.MinY = -90;
		m_Envelope.MaxZ = std::numeric_limits<double>::max();
		m_Envelope.MinZ = std::numeric_limits<double>::max();
	}
};

class FeatureUtils
{
public:

	// Dataset Management
	static void LoadDataset(std::shared_ptr<MapLayer> map, uint32_t OpenFlags);
	static void UnloadDataset(std::shared_ptr<MapLayer> map, std::string& Dataset);

	static void LoadMapDatasets(std::shared_ptr<MapLayer> map);
	static void LoadDatasetLayers(std::shared_ptr<MapLayer> map, std::string _Dataset);
	static void LoadLayers(std::shared_ptr<MapLayer> map, std::shared_ptr<DatasetData> _Dataset);


	static OGRLayer* GetLayerByName(std::shared_ptr<MapLayer> map, std::shared_ptr<DatasetData> dataset, const std::string& layerName);

	// Layer Management
	static void ProjectToOrth(std::shared_ptr<LayerData> _Layer);

	static void TransformToWGS84(std::shared_ptr<LayerData>& _Layer);

	static void ExtractVertices(std::shared_ptr<LayerData> _Layer, DataExtent& extent)
	{
		std::cout << "FeatureUtils::ExtractVertices called for layer: "
			<< (_Layer && _Layer->m_Layer ? _Layer->m_Layer->GetName() : "null")
			<< " | m_features.size()=" << (_Layer ? _Layer->m_features.size() : 0)
			<< std::endl;
		std::for_each(std::execution::par_unseq, _Layer->m_features.begin(), _Layer->m_features.end(), [&](FeatureData& featureData) {
			/*FeatureData& featureData = _Layer->m_features.i*/
			if (featureData.m_Feature == nullptr)
			{
				std::cout << "feature is null: " << std::endl;
				return;
			}
			OGRGeometry* geometry = featureData.m_Feature->GetGeometryRef();
			if (geometry == nullptr)
			{
				std::cout << "geometry is null at index: " << featureData.m_Feature->GetFID() << std::endl;
				return;
			}
			OGRwkbGeometryType geomType = featureData.m_GeomType;

			std::cout << "Extracting vertices for feature index: " << featureData.m_Feature->GetFID() << " with geometry type: " << geomType << std::endl;
			std::cout << "Extracting vertices for feature index: " << featureData.m_Feature->GetFID() << " with geometry type: " << geometry->getGeometryType() << std::endl;
			std::cout << "Extracting vertices for feature index: " << featureData.m_Feature->GetFID() << " with geometry type: " << featureData.m_GeomType << std::endl;

			switch (geomType)
			{
			case wkbPoint:
				// Extract point geometry
				GetPointLayerVerticesEx(_Layer, wkbPoint, featureData, extent);
				break;
			case wkbLineString:
				// Extract line geometry
				GetLineLayerVerticesEx(_Layer, wkbLineString, featureData, extent);
				break;
			case wkbPolygon:
				// Extract polygon geometry
				GetPolygonLayerVerticesEx(_Layer, wkbPolygon, featureData, extent);
				break;
			case wkbPointM:
				// Extract point geometry
				GetPointLayerVerticesEx(_Layer, wkbPointM, featureData, extent);
				break;
			case wkbLineStringM:
				// Extract line geometry
				GetLineLayerVerticesEx(_Layer, wkbLineStringM, featureData, extent);
				break;
			case wkbPolygonM:
				// Extract polygon geometry
				GetPolygonLayerVerticesEx(_Layer, wkbPolygonM, featureData, extent);
				break;
			case wkbPointZM:
				// Extract point geometry
				GetPointLayerVerticesEx(_Layer, wkbPointZM, featureData, extent);
				break;
			case wkbLineStringZM:
				// Extract line geometry
				GetLineLayerVerticesEx(_Layer, wkbLineStringZM, featureData, extent);
				break;
			case wkbPolygonZM:
				// Extract polygon geometry
				GetPolygonLayerVerticesEx(_Layer, wkbPolygonZM, featureData, extent);
				break;
			case wkbMultiPoint:
				// Extract multi-point geometry
				GetMultiPointLayerVerticesEx(_Layer, wkbMultiPoint, featureData, extent);
				break;
			case wkbMultiLineString:
				// Extract multi-line geometry
				GetMultiLineLayerVerticesEx(_Layer, wkbMultiLineString, featureData, extent);
				break;
			case wkbMultiPolygon:
				// Extract multi-polygon geometry
				GetMultiPolygonLayerVerticesEx(_Layer, wkbMultiPolygon, featureData, extent);
				break;
			case wkbGeometryCollection:
				// Extract geometry collection
				std::cout << "Not Implemented type: " << _Layer->m_GeomType << std::endl;
				break;
			case wkbUnknown:
				// Handle unknown geometry type
				std::cout << "Unknown geometry type: " << _Layer->m_GeomType << std::endl;
				break;
			default:
				break;
			}
			});
		//for(int i = 0; i < _Layer->m_features.size(); i++)
		//{
		//	FeatureData& featureData = _Layer->m_features.at(i);
		//	if (featureData.m_Feature == nullptr)
		//	{
		//		std::cout << "feature is null at index: " << i << std::endl;
		//		continue;
		//	}
		//	OGRGeometry* geometry = featureData.m_Feature->GetGeometryRef();
		//	if (geometry == nullptr)
		//	{
		//		std::cout << "geometry is null at index: " << i << std::endl;
		//		continue;
		//	}
		//	OGRwkbGeometryType geomType = featureData.m_GeomType;
		//	
		//	std::cout << "Extracting vertices for feature index: " << i << " with geometry type: " << geomType << std::endl;
		//	std::cout << "Extracting vertices for feature index: " << i << " with geometry type: " << geometry->getGeometryType() << std::endl;
		//	std::cout << "Extracting vertices for feature index: " << i << " with geometry type: " << featureData.m_GeomType << std::endl;

		//	switch (geomType)
		//	{
		//	case wkbPoint:
		//		// Extract point geometry
		//		GetPointLayerVertices(_Layer, wkbPoint, i, extent);
		//		break;
		//	case wkbLineString:
		//		// Extract line geometry
		//		GetLineLayerVertices(_Layer, wkbLineString, i, extent);
		//		break;
		//	case wkbPolygon:
		//		// Extract polygon geometry
		//		GetPolygonLayerVertices(_Layer, wkbPolygon, i, extent);
		//		break;
		//	case wkbPointM:
		//		// Extract point geometry
		//		GetPointLayerVertices(_Layer, wkbPointM, i, extent);
		//		break;
		//	case wkbLineStringM:
		//		// Extract line geometry
		//		GetLineLayerVertices(_Layer, wkbLineStringM, i, extent);
		//		break;
		//	case wkbPolygonM:
		//		// Extract polygon geometry
		//		GetPolygonLayerVertices(_Layer, wkbPolygonM, i, extent);
		//		break;
		//	case wkbPointZM:
		//		// Extract point geometry
		//		GetPointLayerVertices(_Layer, wkbPointZM, i, extent);
		//		break;
		//	case wkbLineStringZM:
		//		// Extract line geometry
		//		GetLineLayerVertices(_Layer, wkbLineStringZM, i, extent);
		//		break;
		//	case wkbPolygonZM:
		//		// Extract polygon geometry
		//		GetPolygonLayerVertices(_Layer, wkbPolygonZM, i, extent);
		//		break;
		//	case wkbMultiPoint:
		//		// Extract multi-point geometry
		//		GetMultiPointLayerVertices(_Layer, wkbMultiPoint, i, extent);
		//		break;
		//	case wkbMultiLineString:
		//		// Extract multi-line geometry
		//		GetMultiLineLayerVertices(_Layer, wkbMultiLineString, i, extent);
		//		break;
		//	case wkbMultiPolygon:
		//		// Extract multi-polygon geometry
		//		GetMultiPolygonLayerVertices(_Layer, wkbMultiPolygon, i, extent);
		//		break;
		//	case wkbGeometryCollection:
		//		// Extract geometry collection
		//		std::cout << "Not Implemented type: " << _Layer->m_GeomType << std::endl;
		//		break;
		//	case wkbUnknown:
		//		// Handle unknown geometry type
		//		std::cout << "Unknown geometry type: " << _Layer->m_GeomType<< std::endl;
		//		break;
		//	default:
		//		break;
		//	}
		//}
	}

private:
	static void GetPointLayerVertices(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, size_t FeatureIndex, DataExtent& extent);
	static void GetLineLayerVertices(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, size_t FeatureIndex, DataExtent& extent);
	static void GetPolygonLayerVertices(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, size_t FeatureIndex, DataExtent& extent);
	static void GetMultiPointLayerVertices(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, size_t FeatureIndex, DataExtent& extent);
	static void GetMultiLineLayerVertices(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, size_t FeatureIndex, DataExtent& extent);
	static void GetMultiPolygonLayerVertices(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, size_t FeatureIndex, DataExtent& extent);
	static void GetPointLayerVerticesEx(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, FeatureData& _FeatureData, DataExtent& extent);
	static void GetLineLayerVerticesEx(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, FeatureData& _FeatureData, DataExtent& extent);
	static void GetPolygonLayerVerticesEx(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, FeatureData& _FeatureData, DataExtent& extent);
	static void GetMultiPointLayerVerticesEx(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, FeatureData& _FeatureData, DataExtent& extent);
	static void GetMultiLineLayerVerticesEx(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, FeatureData& _FeatureData, DataExtent& extent);
	static void GetMultiPolygonLayerVerticesEx(std::shared_ptr<LayerData> _LayerData, OGRwkbGeometryType geomType, FeatureData& _FeatureData, DataExtent& extent);
};

#endif // FEATUREUTILS_H