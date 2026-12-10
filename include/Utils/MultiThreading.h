#ifndef MULTITHREADING_H
#define MULTITHREADING_H
#include "iostream"
#include "FeatureUtils.h"
#include "oneapi/tbb/parallel_for.h"
#include "oneapi/tbb/partitioner.h"

namespace MutiThreadingUtils
{
	struct LoadFeaturesBody
	{
		size_t index;
		std::shared_ptr<LayerData> layer;
		DataExtent& extent;
		int& runningThreadCount;
		LoadFeaturesBody(size_t i, std::shared_ptr<LayerData> l, DataExtent& _extent, int& _runningThreadCount) : index(i), layer(l), extent(_extent), runningThreadCount(_runningThreadCount) {}
		void operator()(const oneapi::tbb::blocked_range<int>& range) const
		{
			runningThreadCount++;
			FeatureData& featureData = layer->m_features[index];
			switch (featureData.m_GeomType)
			{
			case wkbPoint:
				FeatureUtils::GetPointLayerVerticesEx(layer, wkbPoint, featureData, extent);
				break;
			case wkbLineString:
				FeatureUtils::GetLineLayerVerticesEx(layer, wkbLineString, featureData, extent);
				break;
			case wkbPolygon:
				FeatureUtils::GetPolygonLayerVerticesEx(layer, wkbPolygon, featureData, extent);
				break;
			case wkbMultiPoint:
				FeatureUtils::GetMultiPointLayerVerticesEx(layer, wkbMultiPoint, featureData, extent);
				break;
			case wkbMultiLineString:
				FeatureUtils::GetMultiLineLayerVerticesEx(layer, wkbMultiLineString, featureData, extent);
				break;
			case wkbMultiPolygon:
				FeatureUtils::GetMultiPolygonLayerVerticesEx(layer, wkbMultiPolygon, featureData, extent);
				break;
			case wkbGeometryCollection:
				std::cout << "Not Implemented type: " << layer->m_GeomType << std::endl;
				break;
			case wkbUnknown:
				std::cout << "Unknown geometry type: " << layer->m_GeomType << std::endl;
				break;
			default:
				break;
			}
			layer->m_VAO.Bind();
			layer->m_VBO.SetBufferData(layer->m_ProjVertices.data(), layer->m_ProjVertices.size() * sizeof(float));
			layer->m_VAO.LinkAttrib(layer->m_VBO, 0, 3, GL_FLOAT, sizeof(float) * 3, (void*)0);
			layer->m_EBO.SetBufferData(layer->m_ProjIndecies.data(), layer->m_ProjIndecies.size() * sizeof(unsigned int));
			layer->m_VAO.Unbind();
			layer->m_VBO.Unbind();
			layer->m_EBO.Unbind();
			runningThreadCount--;
		}
	};
	class FeatureUtilsMT
	{
	public:

		friend struct LoadFeatures;
		std::shared_ptr<LayerData> m_Layer;
		DataExtent m_Extent;

		int currentThreads = 0;

		void parallelVertexExtraction(oneapi::tbb::affinity_partitioner& affinity)
		{
			ExtractVertices(m_Layer, m_Extent, affinity);
		}

		void ExtractVertices(std::shared_ptr<LayerData> _Layer, DataExtent& extent, oneapi::tbb::affinity_partitioner& affinity)
		{
			std::cout << "FeatureUtils::ExtractVertices called for layer: "
				<< (_Layer && _Layer->m_Layer ? _Layer->m_Layer->GetName() : "null")
				<< " | m_features.size()=" << (_Layer ? _Layer->m_features.size() : 0)
				<< std::endl;
			for (int i = 0; i < _Layer->m_features.size(); i++)
			{
				oneapi::tbb::parallel_for(
					tbb::blocked_range<int>(0, _Layer->m_features.size() - 1),
					LoadFeaturesBody(i, _Layer, extent, currentThreads),
					affinity
				);
			}
		}
	};
}


#endif //MULTITHREADING_H