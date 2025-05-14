#pragma once
#include <cstdint>
#include <glfw3.h>
#include <string>
#include <iostream>

class Window
{
private:
	uint32_t width, height;
	GLFWwindow* window;
public:
	Window(const uint32_t& width, const uint32_t& height,const std::string& title)
	{
		this->width = width;
		this->height = height;
		glfwInit();
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
		window = glfwCreateWindow(width, height, title.c_str(), NULL, NULL);
		if (window == NULL)
		{
			std::cout << "Failed to create GLFW window" << std::endl;
			glfwTerminate();
			return;
		}

		glfwMakeContextCurrent(window);
		glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

	}
	~Window()
	{
		glfwDestroyWindow(window);
	}
	void setCursorPosCallBack(GLFWcursorposfun func) { glfwSetCursorPosCallback(window, func); }

	bool shouldClose() { return glfwWindowShouldClose(window); }
	void swapBuffers() { glfwSwapBuffers(window); }

	GLFWwindow* getWindowPointer() { return window; }
	
};