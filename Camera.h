#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glfw3.h>
#include "Window.hpp"

static float lastX = 0.0f;
static float lastY = 0.0f;

static float yaw = -90.0f;
static float pitch = 0.0f;

class Camera
{
private:
	static glm::vec3 cameraPos;
	static glm::vec3 cameraFront;
	static glm::vec3 cameraUp;
	static bool firstMouse;
public:

	static void setFirstMouse(bool value) { firstMouse = value; }
	static bool getFirstMouse() { return firstMouse; }

	static void initCamera(const glm::vec3& pos)
	{
		setFirstMouse(true);
		cameraPos = pos;
		cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
		cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
	}
	inline static void setCameraFront(const glm::vec3& front) { cameraFront = front; }
	inline static void setCameraPos(const glm::vec3& pos) { cameraPos = pos; }
	
	inline static glm::vec3 getCameraFront() { return cameraFront; }
	inline static glm::vec3 getCameraPos() { return cameraPos; }
	inline static glm::vec3 getCameraUp() { return cameraUp; }
	inline static glm::mat4 getCameraView() { return glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp); }

	static void processCameraInput(Window& window, const float& deltaTime,int& num_of_faces,int& holdTime1, int& holdTime2)
	{
		//printf("%f %f %f\n", Camera::getCameraPos().x, Camera::getCameraPos().y, Camera::getCameraPos().z);
		const float cameraSpeed = 50.0f * deltaTime; // adjust accordingly
		if (glfwGetKey(window.getWindowPointer(), GLFW_KEY_ESCAPE))
			glfwSetWindowShouldClose(window.getWindowPointer(), true);
		if (glfwGetKey(window.getWindowPointer(), GLFW_KEY_W) == GLFW_PRESS)
			Camera::setCameraPos(Camera::getCameraPos() + cameraSpeed * Camera::getCameraFront());
		if (glfwGetKey(window.getWindowPointer(), GLFW_KEY_S) == GLFW_PRESS)
			Camera::setCameraPos(Camera::getCameraPos() - cameraSpeed * Camera::getCameraFront());
		if (glfwGetKey(window.getWindowPointer(), GLFW_KEY_A) == GLFW_PRESS)
			Camera::setCameraPos(Camera::getCameraPos() - glm::normalize(glm::cross(Camera::getCameraFront(), Camera::getCameraUp())) * cameraSpeed);
		if (glfwGetKey(window.getWindowPointer(), GLFW_KEY_D) == GLFW_PRESS)
			Camera::setCameraPos(Camera::getCameraPos() + glm::normalize(glm::cross(Camera::getCameraFront(), Camera::getCameraUp())) * cameraSpeed);
		if (glfwGetKey(window.getWindowPointer(), GLFW_KEY_R) == GLFW_PRESS)
		{
			holdTime1++;
			printf("face %d drawn", (num_of_faces+6) / 6);
		}
		else
			holdTime1 = 0; 
		if (glfwGetKey(window.getWindowPointer(), GLFW_KEY_T) == GLFW_PRESS)
		{
			holdTime2++;
			printf("face %d drawn", (num_of_faces-6) / 6);
		}
		else
			holdTime2 = 0;
	}

	static void cameraMouseCallBack(GLFWwindow* window,double xpos,double ypos)
	{
		if (Camera::getFirstMouse())
		{
			lastX = xpos;
			lastY = ypos;
			Camera::setFirstMouse(false);
		}

		float xoffset = xpos - lastX;
		float yoffset = lastY - ypos;
		lastX = xpos;
		lastY = ypos;

		float sensitivity = 0.1f;
		xoffset *= sensitivity;
		yoffset *= sensitivity;

		yaw += xoffset;
		pitch += yoffset;

		if (pitch > 89.0f)
			pitch = 89.0f;
		if (pitch < -89.0f)
			pitch = -89.0f;

		glm::vec3 direction;
		direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
		direction.y = sin(glm::radians(pitch));
		direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
		Camera::setCameraFront(glm::normalize(direction));
	}
};
