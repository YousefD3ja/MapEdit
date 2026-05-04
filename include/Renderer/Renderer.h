#ifndef RENDERER_H
#define RENDERER_H

#include "gdal_vector_cpp.h"
#include "glm/gtc/matrix_transform.hpp"
#include "imgui.h"
#include <string>
#include <vector>
#include <array>
#include "buffer.h"
#include "Camera.h"
#include "shader.h"
#include "texture.h"
#include <execution>
#include <algorithm>
#include <limits>
#include "Utils/FeatureUtils.h"

class Renderer
{
public:
	Renderer() = default;
	void RenderDataset(Application* app, FBO& fbo, DatasetData& _Dataset, DataExtent& extent, glm::vec4& Color, ImVec2 dimentions, Camera::Camera& cam);
	void RenderLayer(Application* app, FBO& fbo, std::shared_ptr<LayerData> _layer, DataExtent& extent, glm::vec4& Color, ImVec2 dimentions, Camera::Camera& cam);
	void RenderPointLayer(Application* app, FBO& fbo, std::shared_ptr<LayerData> _layer, DataExtent& extent, glm::vec4& Color, ImVec2 dimentions, Camera::Camera& cam);
	void RenderLineLayer(Application* app, FBO& fbo, std::shared_ptr<LayerData> _layer, DataExtent& extent, glm::vec4& Color, ImVec2 dimentions, Camera::Camera& cam);
	void RenderPolygonLayer(Application* app, FBO& fbo, std::shared_ptr<LayerData> _layer, DataExtent& extent, glm::vec4& Color, ImVec2 dimentions, Camera::Camera& cam);
};

#endif //RENDERER_H