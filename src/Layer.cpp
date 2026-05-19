#include "Layer.h"
#include "Application.h"


// layer window
void Layer::OnAttach()
{
	std::cout << "Layer attached" << std::endl;
}

void Layer::OnDetach()
{
	std::cout << "Layer detached" << std::endl;
}
void Layer::OnUIRender()
{
	ImGui::Begin("Main");
	ImGui::Text("This is the scene");
	ImGui::End();
}

void Layer::OnUpdate(bool& IsValid)
{
}

// Main window
void MainLayer::OnUIRender()
{
	ImGui::Begin("Main");
	ImGui::Text("This is the scene");
	ImGui::End();
}

void MainLayer::OnUpdate(bool& IsValid)
{
}

// Scene window
void SceneLayer::OnUIRender()
{
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	std::string windowIdentifier = p_Name + "##" + std::to_string(pID);
	if(ImGui::Begin(windowIdentifier.c_str(), &is_open))
	{
		ImVec2 viewportSize = ImGui::GetContentRegionAvail();
		Scene.Bind();
		Scene.SetTextureAttatchment(GL_TEXTURE_2D, GL_RGBA, viewportSize.x, viewportSize.y, GL_UNSIGNED_BYTE);
		Scene.SetViewport(viewportSize.x, viewportSize.y);
		Scene.texture.Bind();
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_SCISSOR_TEST);
		glClearColor((float)info.Color.x, (float)info.Color.y, (float)info.Color.z, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
		Scene.texture.Unbind();
		Scene.Unbind();
		ImGui::Image((ImTextureID)(intptr_t)Scene.texture.handle, viewportSize, ImVec2(0, 1), ImVec2(1, 0));
	}
	ImGui::End();
	ImGui::PopStyleVar();
	ImGui::PopStyleVar();
	ImGui::PopStyleVar();
}

void SceneLayer::OnAttach()
{
	info = { "Scene", {0.45f, 0.55f, 0.60f, 1.00f} };

	Scene.CheckStatus();
	Scene.Bind();
	Scene.SetTextureAttatchment(GL_RGBA, GL_RGBA, 512, 512, GL_UNSIGNED_BYTE);
	Scene.CheckStatus();
	Scene.Unbind();
}

void SceneLayer::OnUpdate(bool& IsValid)
{
	if (is_open == false)
	{
		app->RemoveLayer(this->pID);
		IsValid = false;
		return;
	}
}

// Map Layer

void MapLayer::OnUIRender()
{
	ImGui::SetNextWindowSize(ImVec2(800, 600), ImGuiCond_FirstUseEver);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	std::string windowIdentifier = p_Name + "##" + std::to_string(pID);
	if (ImGui::Begin(windowIdentifier.c_str(), &is_open))
	{

		MousePos = ImGui::GetMousePos();
		WindowPos = ImGui::GetWindowPos();
		WindowSize = ImGui::GetWindowSize();

		mapCamera.UpdateCamera();

		ImVec2 CursorPos = ImGui::GetCursorScreenPos();
		ImVec2 viewportSize = ImGui::GetContentRegionAvail();

		// Guard: nothing to render if no space
		if (viewportSize.x <= 0.0f || viewportSize.y <= 0.0f)
		{
			ImGui::End();
			ImGui::PopStyleVar();
			return;
		}

		// Convert to integer framebuffer size (must be >= 1)
		int fbWidth = std::max(1, static_cast<int>(viewportSize.x));
		int fbHeight = std::max(1, static_cast<int>(viewportSize.y));

		// Compute GL Y (OpenGL origin is bottom-left, ImGui is top-left)
		ImGuiIO& io = ImGui::GetIO();
		int displayHeight = static_cast<int>(io.DisplaySize.y);
		int glX = static_cast<int>(CursorPos.x);
		int glY = displayHeight - (static_cast<int>(CursorPos.y) + fbHeight);

		// Bind framebuffer and resize texture/viewport to match the ImGui content region
		Scene.Bind();
		Scene.SetTextureAttatchment(GL_TEXTURE_2D, GL_RGBA, fbWidth, fbHeight, GL_UNSIGNED_BYTE);
		Scene.SetViewport(fbWidth, fbHeight);

		// Prepare GL state to render into the framebuffer area
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_SCISSOR_TEST);

		// Set viewport and scissor to the area of the ImGui window content region (in GL coordinates)
		glViewport(0, 0, fbWidth, fbHeight);
		glScissor(0, 0, fbWidth, fbHeight);

		// Clear the framebuffer
		glClearColor(p_clear_color.x, p_clear_color.y, p_clear_color.z, p_clear_color.w);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

		// Render datasets' active layers into the framebuffer

		for (auto& dataset : m_datasets)
		{
			for (auto& layer : dataset->Layers)
			{
				if (layer->IsActive)
				{
					OGRLayer* ogrLayer = layer->m_Layer;
					if (ogrLayer != nullptr)
					{
						//std::cout << ogrLayer->GetGeomType() << std::endl;
						renderer.RenderLayer(app, Scene, layer, m_Envelope, layer->Color, ImVec2(viewportSize.x + CursorPos.x, viewportSize.y + CursorPos.y), mapCamera);
					}
				}
			}
		}

		// Unbind texture/framebuffer
		Scene.texture.Unbind();
		Scene.Unbind();

		// Display the framebuffer texture in ImGui using the same size as the content region
		ImGui::Image((ImTextureID)(intptr_t)Scene.texture.handle, viewportSize, ImVec2(0, 1), ImVec2(1, 0));
	}

	ImGui::End();
	ImGui::PopStyleVar();

	// Restore GL scissor state if needed by other code (optional):
	// glDisable(GL_SCISSOR_TEST);
}

void MapLayer::OnAttach()
{
	info = { "Map", {0.45f, 0.55f, 0.60f, 1.00f} };

	Scene.CheckStatus();
	Scene.Bind();
	Scene.SetTextureAttatchment(GL_RGBA, GL_RGBA, 512, 512, GL_UNSIGNED_BYTE);
	Scene.CheckStatus();
	Scene.Unbind();
}

void MapLayer::OnUpdate(bool& IsValid)
{

	if (is_open == false)
	{
		app->RemoveLayer(this->pID);
		IsValid = false;
		return;
	}

	app->CameraTransform = glm::translate(app->CameraTransform, glm::vec3(MouseDelta.x, MouseDelta.y, 0.0f));
	MouseDelta = ImVec2(0, 0);

	ImVec2 relativeMousePos = ImVec2((MousePos.x - WindowPos.x) / WindowSize.x, (MousePos.y - WindowPos.y)/WindowSize.y);


	ImVec2 WGS84Coords;

	WGS84Coords.x = (((relativeMousePos.x * WindowSize.x) / 6378137.0f) * 180.0f / 3.14159265358979323846f);
	WGS84Coords.y = (2 * glm::atan(glm::exp(relativeMousePos.y * WindowSize.y)) - 3.14159265358979323846f / 2.0f) * 180.0f / 3.14159265358979323846f;

	/*WGS84Coords.x = (relativeMousePos.x * 360.0f) - 180.0f;
	WGS84Coords.y = (relativeMousePos.y * 180.0f) - 90.0f;*/

	// flipping y coordinate to match the typical WGS84 coordinate system where positive y is north and negative y is south
	//WGS84Coords.y = -WGS84Coords.y;
	
	
	WGS84Coords.x = (WGS84Coords.x > 180) ? 180 : WGS84Coords.x;
	WGS84Coords.x = (WGS84Coords.x < -180) ? -180 : WGS84Coords.x;
	WGS84Coords.y = (WGS84Coords.y > 90) ? 90 : WGS84Coords.y;
	WGS84Coords.y = (WGS84Coords.y < -90) ? -90 : WGS84Coords.y;



	ImVec2& coords = app->GetLayerByType<ContentLayer>()->Coords;
	/*coords.x = relativeMousePos.x;
	coords.y = relativeMousePos.y;*/
	coords.x = WGS84Coords.x;
	coords.y = WGS84Coords.y;
}

// Content Layer

void ContentLayer::OnUIRender()
{
	//app->test();
	std::string windowIdentifier = p_Name + "##" + std::to_string(pID);
	if (ImGui::Begin(windowIdentifier.c_str(), &is_open))
	{
		if(ImGui::CollapsingHeader("Contents"))
		{
			for (std::shared_ptr<Layer> layer : app->GetLayerStack())
			{
				ImGui::PushID(layer.get());
				if (std::dynamic_pointer_cast<MapLayer>(layer))
				{
					std::shared_ptr<MapLayer> mapLayer = std::dynamic_pointer_cast<MapLayer>(layer);
					if (ImGui::CollapsingHeader(mapLayer->p_Name.c_str()))
					{
						ImGui::InputText("Rename", &mapLayer->tempName);
						ImGui::SameLine();
						if (ImGui::Button("Apply Name Change"))
						{
							mapLayer->p_Name = mapLayer->tempName;
						}
						ImGui::Text("X: %.1f, Y: %.1f", Coords.x, Coords.y);
						ImGui::InputText("Open Dataset: ", &mapLayer->DatasetPath);
						ImGui::SameLine();
						if (ImGui::Button("Browse")) {
							IGFD::FileDialogConfig config;
							config.path = ".";
							ActiveLayerPid = mapLayer->pID;
							ImGuiFileDialog::Instance()->OpenDialog("ChooseFileDlgKey", "Choose File", ".(([a-z]))"/* ".shp,.gdb"*/, config);
						}
						//// display
						//if (ImGuiFileDialog::Instance()->Display("ChooseFileDlgKey")) {
						//	if (ImGuiFileDialog::Instance()->IsOk()) { // action if OK
						//		mapLayer->DatasetPath = ImGuiFileDialog::Instance()->GetFilePathName();
						//		mapLayer->currentPath = ImGuiFileDialog::Instance()->GetCurrentPath();
						//		// action
						//	}

						//	// close
						//	ImGuiFileDialog::Instance()->Close();
						//}
						if (ImGui::Button("Open vector Dataset"))
						{
							FeatureUtils::LoadDataset(mapLayer, GDAL_OF_VECTOR);
							//LoadDataset(mapLayer->DatasetPath, GDAL_OF_VECTOR);
							FeatureUtils::LoadDatasetLayers(mapLayer, mapLayer->DatasetPath);
							//LoadAllLayers();
						}
						if (ImGui::Button("ReLoad Layers"))
						{
							FeatureUtils::LoadMapDatasets(mapLayer);
						}

						for (auto& dataset : mapLayer->m_datasets)
						{
							if (ImGui::CollapsingHeader(("Dataset Name: " + dataset->DatasetName).c_str()))
							{
								if (ImGui::Button(("UnLoad: " + dataset->DatasetName).c_str()))
								{
									FeatureUtils::UnloadDataset(mapLayer, dataset->DatasetName);
									break;
								}
								if (ImGui::Button((dataset->DatasetName + ": Load Layers").c_str()))
								{
									FeatureUtils::LoadDatasetLayers(mapLayer, dataset->Dataset->GetDescription());
									break;
								}
								ImGui::NewLine();
								ImGui::BeginGroup();
								if (ImGui::BeginListBox(("##" + dataset->DatasetName + ": Layers").c_str()))
								{
									ImGui::NewLine();
									if (dataset->Layers.empty())
									{
										ImGui::Text("Dataset in Empty: No layers loaded");
									}
									for (auto& layer : dataset->Layers)
									{
										ImGui::Text(layer->m_Layer->GetName());
										ImGui::SameLine();
										//ImGui::PushStyleColor
										ImGui::ColorEdit4((std::string("##") + layer->m_Layer->GetName()).c_str(), (float*)&layer->Color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoAlpha);
									}
									ImGui::EndListBox();
								}
								ImGui::EndGroup();
							}
						}
					}
				}
				ImGui::PopID();
			}
		}
	}

	ImGui::End();
}

void ContentLayer::OnUpdate(bool& IsValid)
{

	if (ImGuiFileDialog::Instance()->Display("ChooseFileDlgKey")) {
		if (ImGuiFileDialog::Instance()->IsOk()) { // action if OK
			std::string FilePath = ImGuiFileDialog::Instance()->GetFilePathName();
			std::string currentPath = ImGuiFileDialog::Instance()->GetCurrentPath();
			// action

			if (ActiveLayerPid >= 0 && ActiveLayerPid < app->GetLayerStack().size())
			{
				std::shared_ptr<MapLayer> mapLayer = app->GetLayerByPID<MapLayer>(ActiveLayerPid);
				if (mapLayer)
				{
					mapLayer->DatasetPath = FilePath;
					mapLayer->currentPath = currentPath;
				}
				else
				{
					std::cerr << "Failed to find MapLayer with ID: " << ActiveLayerPid << std::endl;
				}
				ActiveLayerPid = -1; // reset after use
			}

		}

		// close
		ImGuiFileDialog::Instance()->Close();
	}

	if (is_open == false)
	{
		app->RemoveLayer(this->pID);
		IsValid = false;
		return;
	}
}

void ContentLayer::OnAttach()
{
	GDALAllRegister();
}

// Content Layer End

// Info Layer

void InfoLayer::OnUIRender()
{
	ImGui::Begin("InfoLayer", &is_open);                          // Create a window called "Hello, world!" and append into it.

	ImGui::InputText("Open File: ", Filebuffer, sizeof Filebuffer * 255);
	ImGui::InputText("Open Layer: ", Layerbuffer, sizeof Layerbuffer * 255);

	if (ImGui::Button("Open Dataset"))
	{
		OpenDataset(Filebuffer);
	}
	if (ImGui::Button("Open Layer"))
	{
		GetLayer(Layerbuffer);
	}

	ImGui::Text("Opened File: ", FilePath.c_str());               // Display some text (you can use a format strings too)
	if(poDataset != nullptr)
		ImGui::Text("Number of Layers: %d", poDataset->GetLayerCount());
	else
		ImGui::Text("No dataset loaded!");
	if(poLayer != nullptr)
		ImGui::Text("Current Layer: %s", poLayer->GetName());
	else
		ImGui::Text("No layer loaded!");

	if(poDataset != nullptr)
	{
		ImGui::Text("Spacial Reference: %s", poDataset->GetSpatialRef()->GetName());
		for (auto layer : poDataset->GetLayers())
		{
			//poDataset->SetProjection("WGS64");
			ImGui::Text("Layer Name: %s", layer->GetName());
			for (int featureIndex = 0; featureIndex < layer->GetFeatureCount(); featureIndex++)
			{
				
				auto feature = layer->GetFeature(featureIndex);
				auto geometry = feature->GetGeometryRef();
				auto temp = geometry->getGeometryType();
				if(geometry->getGeometryType() == OGRwkbGeometryType::wkbPoint)
				{
					ImGui::Text("Feature Count: %d", featureIndex);
					ImGui::Text("Feature X: %f", geometry->toPoint()->getX());
					ImGui::Text("Feature Y: %f", geometry->toPoint()->getY());
					ImGui::Text("Feature Z: %f", geometry->toPoint()->getZ());
				}
				else std::cout << "Not a point geometry" << std::endl;
			}
			ImGui::NewLine();
		}
	}

	ImGui::End();
}

void InfoLayer::OnUpdate(bool& IsValid)
{
}

void InfoLayer::OnAttach()
{
	GDALAllRegister();
	memset(Filebuffer, 0, sizeof(Filebuffer));
	memset(Layerbuffer, 0, sizeof(Layerbuffer));
}


// Info Layer End


