#pragma once
#include <string>
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

class Shader
{
private:
	unsigned int vertexID;
	unsigned int fragmentID;
	unsigned int programID;
private:
	void addVertexSource(const std::string& vertexPath);
	void addFragmentSource(const std::string& fragmentPath);
	void compileShaders();
	void linkProgram();
public:
	Shader(const std::string& vertexName,const std::string& fragName);

	void bind();
	void unbind();

	inline void setUniform1f(const std::string& uniformName,const float& value) { 
		bind();
		glUniform1f(glGetUniformLocation(programID, uniformName.c_str()), value); 
	}
	inline void setUniform1i(const std::string& uniformName, const int& value) {
		bind();
		glUniform1i(glGetUniformLocation(programID, uniformName.c_str()), value);
	}
	inline void setUniformMat4f(const std::string& uniformName,const glm::mat4 transform)
	{
		bind();
		glUniformMatrix4fv(glGetUniformLocation(programID, uniformName.c_str()),1,GL_FALSE,glm::value_ptr(transform));
	}
	inline void setUniformVec3(const std::string& uniformName, const glm::vec3 value)
	{
		bind();
		glUniform3fv(glGetUniformLocation(programID, uniformName.c_str()), 1, glm::value_ptr(value));
	}

};