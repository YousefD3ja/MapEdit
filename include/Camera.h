#ifndef CAMERA_H
#define CAMERA_H

#include "glm/glm.hpp"
#include "imgui.h"

namespace Camera	
{
	class Camera
	{
		glm::vec3 Position = glm::vec3(0.0f, 0.0f, 100.0f);
		glm::vec3 Front = glm::vec3(0.0f, 0.0f, -1.0f);
		glm::vec3 Up = glm::vec3(0.0f, 1.0f, 0.0f);
		glm::vec3 Right = glm::vec3(1.0f, 0.0f, 0.0f);

		void Move(glm::vec2 Delta, float wheelScrolls, glm::vec2 UnitsPerPixel)
		{
			Position += Right * (Delta.x * UnitsPerPixel.x);
			Position += Up * (Delta.y * UnitsPerPixel.y);
			//Position.z += wheelScrolls * 0.01;
		}
		void MoveVertical(int wheelScrolls, float Sensitivity)
		{
			Position.z -= wheelScrolls * (Sensitivity > 0 ? Sensitivity : 0.00001f);
		}

		void UpdateCursorZoom(ImGuiIO& io, float zoomSpeed)
		{
			glm::vec3 cursorWorldPos = GetCursorWorldPosition(io);
			glm::vec3 RayDirection = cursorWorldPos - Position;

			float TargetDistance = glm::length(RayDirection);
			float ScrollAmount = io.MouseWheel * zoomSpeed * TargetDistance;
			glm::vec3 zoomDirection = glm::normalize(cursorWorldPos - Position);
			Position += zoomDirection * ScrollAmount;
		}

		glm::vec3 GetMouseRayDirection(ImGuiIO& io)
		{

		}

		glm::vec3 GetCursorWorldPosition(ImGuiIO& io)
		{
			// calculate the world dimentions based on the current zoom level
			float FrustumHeight = 2.0f * Position.z * tan(glm::radians(45.0f) / 2.0f);
			float FrustumWidth = FrustumHeight * (io.DisplaySize.x / io.DisplaySize.y);
			// calculate World Units per Pixel
			float UnitsPerPixelX = FrustumWidth / io.DisplaySize.x;
			float UnitsPerPixelY = FrustumHeight / io.DisplaySize.y;
			glm::vec3 CursorWorldPos = Position + Front * Position.z + Right * (io.MousePos.x - io.DisplaySize.x / 2.0f) * UnitsPerPixelX + Up * (io.MousePos.y - io.DisplaySize.y / 2.0f) * UnitsPerPixelY;
			return CursorWorldPos;
		}

	public:
		void UpdateCamera()
		{
			ImGuiIO& io = ImGui::GetIO();

			if (ImGui::IsWindowHovered() && ImGui::IsMouseDown(ImGuiMouseButton_Left))
			{
				// calculate the world dimentions based on the current zoom level
				float FrustumHeight = 2.0f * Position.z * tan(glm::radians(45.0f) / 2.0f);
				float FrustumWidth = FrustumHeight * (io.DisplaySize.x / io.DisplaySize.y);

				// calculate World Units per Pixel
				float UnitsPerPixelX = FrustumWidth / io.DisplaySize.x;
				float UnitsPerPixelY = FrustumHeight / io.DisplaySize.y;


				Move(glm::vec2(-io.MouseDelta.x, io.MouseDelta.y), io.MouseWheel, glm::vec2(UnitsPerPixelX, UnitsPerPixelY));
				if(Position.x > 180.0f) Position.x = 180.0f;
				if(Position.x < -180.0f) Position.x = -180.0f;
				if (Position.y > 90.0f) Position.y = 90.0f;
				if (Position.y < -90.0f) Position.y = -90.0f;
			}
			if (io.MouseWheel != 0 && ImGui::IsWindowHovered())
			{
				UpdateCursorZoom(io, 0.05);
			}
		}

		glm::mat4 GetViewMatrix()
		{
			return glm::lookAt(Position, Position + Front, Up);
		}

	};
}
#endif //CAMERA_H