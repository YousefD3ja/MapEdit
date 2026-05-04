#include "Renderer/Renderer.h"
#include "Application.h" 


void Renderer::RenderDataset(Application* app, FBO& fbo, DatasetData& _Dataset, DataExtent& extent, glm::vec4& Color, ImVec2 dimentions, Camera::Camera& cam)
{
	for(auto& layer : _Dataset.Layers)
	{
		RenderLayer(app, fbo, layer, extent, Color, dimentions, cam);
	}
}

// PSEUDOCODE / PLAN:
// 1. Query the layer extent via GetExtent3D.
// 2. Compute world bounds: worldWidth = maxX - minX, worldHeight = maxY - minY.
// 3. Handle degenerate extents (width/height <= EPS): expand slightly to avoid zero-size projections.
// 4. Compute world center as midpoint of min/max.
// 5. Compute half extents (halfW, halfH).
// 6. Maintain aspect ratio between world and framebuffer by expanding the smaller half-extent.
// 7. Apply zoom: larger zoom -> smaller visible half-extents (zoom in).
// 8. Build orthographic projection using world-space left/right/top/bottom so that the layer fits the ImGui/FBO window.
// 9. Activate shader, set uniforms (projection, view, color, zoom), call RenderFunc, then deactivate shader.
// 10. Keep near/far large enough to encompass Z extents; leave other rendering behavior unchanged.
//
// Implementation notes:
// - Use extent.Min/Max values directly so every layer is projected to the ImGui window.
// - Use a small EPS to guard against divide-by-zero and degenerate layers (single point/line).
// - Respect provided 'dimentions' for framebuffer aspect ratio.
// - Preserve existing shader uniform names and calls.

static void Render(Application* app, FBO& fbo, std::shared_ptr<LayerData> _layer, DataExtent& extent, glm::vec4& Color, ImVec2 dimentions, Camera::Camera& cam, const std::function<void(std::shared_ptr<Shader>)>& RenderFunc, float zoom = 1.0f)
{

	// Compute world bounds from extent
	float minX = static_cast<float>(extent.m_Envelope.MinX);
	float minY = static_cast<float>(extent.m_Envelope.MinY);
	float maxX = static_cast<float>(extent.m_Envelope.MaxX);
	float maxY = static_cast<float>(extent.m_Envelope.MaxY);

	float worldWidth = extent.m_Envelope.MaxX - extent.m_Envelope.MinX;
	float worldHeight = extent.m_Envelope.MaxY - extent.m_Envelope.MinY;

	// Guard degenerate extents (single point/line) with a small epsilon expansion
	const float EPS = 1e-3f; // small world units; adjust if needed
	if (worldWidth <= EPS)
	{
		// Expand symmetrically around center
		float centerX = 0;
		minX = centerX - 0.5f;
		maxX = centerX + 0.5f;
		worldWidth = maxX - minX;
	}
	if (worldHeight <= EPS)
	{
		float centerY = 0;
		minY = centerY - 0.5f;
		maxY = centerY + 0.5f;
		worldHeight = maxY - minY;
	}

	// Maintain aspect ratio between world and framebuffer
	float fbAspect = (dimentions.y > 0.0f) ? (dimentions.x / dimentions.y) : 1.0f;
	float worldAspect = worldWidth / worldHeight;

	float halfW = worldWidth / 2;
	float halfH = worldHeight / 2;
	if (fbAspect > worldAspect)
	{
		// framebuffer is wider -> expand world width to match framebuffer aspect
		halfW = halfH * fbAspect;
	}
	else
	{
		// framebuffer is taller -> expand world height to match framebuffer aspect
		halfH = halfW / fbAspect;
	}

	// Apply zoom: zoom > 1 => zoom in (reduce visible half extents), zoom < 1 => zoom out
	const float MIN_ZOOM = 1e-6f;
	if (!(zoom > 0.0f)) zoom = 1.0f;
	zoom = std::max(zoom, MIN_ZOOM);
	halfW /= zoom;
	halfH /= zoom;

	// Compute world center from the layer extent
	float centerX = 0;
	float centerY = 0;

	float left = centerX - halfW;
	float right = centerX + halfW;
	float bottom = centerY - halfH;
	float top = centerY + halfH;



	// Projection and view in world coordinates so each layer fills the ImGui window appropriately
	//glm::mat4 projection = glm::ortho(left, right, bottom, top, -1.0f, 10000.0f);
	glm::mat4 projection = glm::perspective(glm::radians(45.0f), dimentions.x / dimentions.y, 0.0f, 10000.0f);
	//glm::mat4 projection(1.0f);
	glm::mat4 view = glm::mat4(1.0f);

	// Prepare shader
	auto shader = app->GetShader<Shader>(0);
	if (shader)
	{
		shader->Avtivate();
		shader->setMat4("uProjection", projection);
		shader->setMat4("uView", cam.GetViewMatrix());
		shader->setVec4("uColor", Color);
		// Optionally expose zoom to shader if needed:
		shader->setFloat("uZoom", zoom);
	}

	// user defined rendering function
	if (RenderFunc)
		RenderFunc(shader);

	if (shader)
	{
		shader->Deactivate();
	}
}

void Renderer::RenderLayer(Application* app, FBO& fbo, std::shared_ptr<LayerData> _LayerData, DataExtent& extent, glm::vec4& Color, ImVec2 dimentions, Camera::Camera& cam)
{
	switch (_LayerData->m_GeomType)
	{
		case wkbPoint:
			// Render point geometry
			std::cout << "Rendering point layer: " << _LayerData->m_Layer->GetName() << std::endl;
			Renderer::RenderPointLayer(app, fbo, _LayerData, extent, Color, dimentions, cam);
			break;
		case wkbPointM:
			// Render point geometry
			Renderer::RenderPointLayer(app, fbo, _LayerData, extent, Color, dimentions, cam);
			break;
		case wkbPointZM:
			// Render point geometry
			Renderer::RenderPointLayer(app, fbo, _LayerData, extent, Color, dimentions, cam);
			break;
		case wkbLineString:
			// Render line geometry
			Renderer::RenderLineLayer(app, fbo, _LayerData, extent, Color, dimentions, cam);
			break;
		case wkbLineStringM:
			// Render line geometry
			Renderer::RenderLineLayer(app, fbo, _LayerData, extent, Color, dimentions, cam);
			break;
		case wkbLineStringZM:
			// Render line geometry
			Renderer::RenderLineLayer(app, fbo, _LayerData, extent, Color, dimentions, cam);
			break;
		case wkbPolygon:
			// Render polygon geometry
			Renderer::RenderPolygonLayer(app, fbo, _LayerData, extent, Color, dimentions, cam);
			break;
		case wkbPolygonM:
			// Render polygon geometry
			Renderer::RenderPolygonLayer(app, fbo, _LayerData, extent, Color, dimentions, cam);
			break;
		case wkbPolygonZM:
			// Render polygon geometry
			Renderer::RenderPolygonLayer(app, fbo, _LayerData, extent, Color, dimentions, cam);
			break;
	default:
		std::cout << "Unsupported geometry type: " << _LayerData->m_GeomType << std::endl;
		break;
	}
}

static inline float ReRange(float value, float oldMin, float oldMax, float newMin, float newMax)
{
	return ((value - oldMin) / (oldMax - oldMin)) * (newMax - newMin) + newMin;
}

void Renderer::RenderPointLayer(Application* app, FBO& fbo, std::shared_ptr<LayerData> _layer, DataExtent& extent, glm::vec4& Color, ImVec2 dimentions, Camera::Camera& cam)
{
	// Use default zoom (1.0f). To change zoom for this layer, call the internal Render with a zoom
	// argument: e.g. Render(app, fbo, layer, Color, dimentions, RenderFunc, 2.0f);
	Render(app, fbo, _layer, extent, Color, dimentions, cam, [&](std::shared_ptr<Shader> shader) -> void
	{
			// Single-vertex VBO at origin. We'll translate per-instance via model matrix.
			float pointData[3] = { 0.0f, 0.0f, 0.0f };

			/*VAO pointVAO;
			pointVAO.Bind();
			VBO pointVBO(_layer->m_ProjVertices.data(), _layer->m_ProjVertices.size() * sizeof(float));
			pointVBO.Bind();
			pointVAO.LinkAttrib(pointVBO, 0, 3, GL_FLOAT, sizeof(float), (void*)0);
			pointVAO.Unbind();
			pointVBO.Unbind();*/

			// Render to FBO
			fbo.Bind();
			fbo.texture.Bind();
			//pointVAO.Bind();
			// Adjust point size as desired; could be screen-space dependent.
			/*shader->setFloat("uMaxOffset", 0.0f);
			shader->setFloat("uStrength", 1.0f);
			shader->setVec3("uWorldCenter", glm::vec3(0.0f));*/
			_layer->m_VAO.Bind();
			glEnable(GL_PRIMITIVE_RESTART);
			glPrimitiveRestartIndex(0xffff); // Assuming 32-bit unsigned int for restart index
			glPointSize(0.1f);
			glDrawElements(GL_POINTS, static_cast<GLsizei>(_layer->m_ProjIndecies.size()), GL_UNSIGNED_INT, (void*)0);
			//glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(_layer->m_ProjVertices.size()));
			std::cout << "Rendered " << _layer->m_vertices.size()<< " points for layer: " << _layer->m_Layer->GetName() << std::endl;

			
			_layer->m_VAO.Unbind();
			//pointVAO.Unbind();
			fbo.texture.Unbind();
			fbo.Unbind();
	}, app->zoom);	
}

struct lineData
{
	size_t lineIndex;
	size_t lineSize;
};

void Renderer::RenderLineLayer(Application* app, FBO& fbo, std::shared_ptr<LayerData> _layer, DataExtent& extent, glm::vec4& Color, ImVec2 dimentions, Camera::Camera& cam)
{
	// Render line geometry
	// Collect points from layer
	_layer->m_Layer->ResetReading();

	Render(app, fbo, _layer, extent, Color, dimentions, cam, [&](std::shared_ptr<Shader> shader) -> void
		{
			// Render to FBO
			fbo.Bind();
			fbo.texture.Bind();

			// For each line create VBO/VAO and draw all its points so they are transformed equally.

			//VAO lineVAO;
			//lineVAO.Bind();

			//// Create VBO with contiguous vertex data
			//VBO lineVBO(_layer->m_ProjVertices.data(), _layer->m_ProjVertices.size() * sizeof(glm::vec3));
			//lineVBO.Bind();

			//// Link position attribute (location = 0)
			//lineVAO.LinkAttrib(lineVBO, 0, 3, GL_FLOAT, sizeof(float) * 3, (void*)0);

			//// Unbind VBO/VAO setup state
			//lineVAO.Unbind();
			//lineVBO.Unbind();

			// Draw
			//lineVAO.Bind();
			_layer->m_VAO.Bind();
			glEnable(GL_PRIMITIVE_RESTART);
			glPrimitiveRestartIndex(0xffff);
			//glDrawArrays(GL_LINE_STRIP, 0, static_cast<GLsizei>(_layer->m_ProjVertices.size()));
			glDrawElements(GL_LINE_STRIP, static_cast<GLsizei>(_layer->m_ProjIndecies.size()), GL_UNSIGNED_INT, (void*)0);

			_layer->m_VAO.Unbind();
			//lineVAO.Unbind();

			fbo.texture.Unbind();
			fbo.Unbind();
		}, app->zoom
	);
}

void Renderer::RenderPolygonLayer(Application* app, FBO& fbo, std::shared_ptr<LayerData> _layer, DataExtent& extent, glm::vec4& Color, ImVec2 dimentions, Camera::Camera& cam)
{
	// Render polygon geometry
	// Render line geometry
	// Collect points from layer
	Render(app, fbo, _layer, extent, Color, dimentions, cam, [&](std::shared_ptr<Shader> shader) -> void
		{
			// Render to FBO
			fbo.Bind();
			fbo.texture.Bind();

			//VAO lineVAO;
			//lineVAO.Bind();

			//// Create VBO with contiguous vertex data
			//VBO lineVBO(_layer->m_ProjVertices.data(), _layer->m_ProjVertices.size() * sizeof(float));
			//lineVBO.Bind();

			//// Link position attribute (location = 0)
			//lineVAO.LinkAttrib(lineVBO, 0, 3, GL_FLOAT, sizeof(float) * 3, (void*)0);

			//// Unbind VBO/VAO setup state
			//lineVAO.Unbind();
			//lineVBO.Unbind();

			// Draw
			//lineVAO.Bind();
			_layer->m_VAO.Bind();
			glEnable(GL_PRIMITIVE_RESTART);
			glPrimitiveRestartIndex(0xffff);
			//glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(_layer->m_ProjVertices.size()));
			//glDrawElements(GL_POLYGON, static_cast<GLsizei>(_layer->m_ProjIndecies.size()), GL_UNSIGNED_INT, (void*)0);
			glDrawElements(GL_LINE_STRIP, static_cast<GLsizei>(_layer->m_ProjIndecies.size()), GL_UNSIGNED_INT, (void*)0);
			_layer->m_VAO.Unbind();

			fbo.texture.Unbind();
			fbo.Unbind();
		}, app->zoom /* example zoom to make polygons bigger, adjust as needed */
	);
}