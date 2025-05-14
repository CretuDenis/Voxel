#define _CRT_SECURE_NO_WARNINGS
#include "Shader.h"
#include <fstream>
#include <iostream>
#include <vector>
#include <string.h>

static char* extractFile(const std::string& filePath)
{
	std::fstream fin(filePath.c_str(), std::fstream::in);
	char ch;
	std::string source_code = "";
	while (fin >> std::noskipws >> ch) {
		std::string aux = " ";
		aux[0] = ch;
		source_code += aux;
	}
	char* c_string = new char[source_code.length() + 1];
	strcpy(c_string, source_code.c_str());
	return c_string;
}

Shader::Shader(const std::string& vertexName, const std::string& fragName)
{
	addVertexSource(vertexName);
	addFragmentSource(fragName);
	linkProgram();
}

void Shader::addVertexSource(const std::string& vertexPath)
{
	vertexID = glCreateShader(GL_VERTEX_SHADER);
	char* source_code = extractFile(vertexPath);
	glShaderSource(vertexID, 1, &source_code, NULL);
	glCompileShader(vertexID);
	GLint success;
	glGetShaderiv(vertexID, GL_COMPILE_STATUS, &success);
	if (!success) {
		GLint logLength;
		glGetShaderiv(vertexID, GL_INFO_LOG_LENGTH, &logLength);
		char* infoLog = new char[logLength];
		glGetShaderInfoLog(vertexID, logLength, &logLength, infoLog);
		std::cerr << "Vertex Compilation Failed: " << infoLog << std::endl;
		delete[] infoLog;
	}
}
void Shader::addFragmentSource(const std::string& fragmentPath)
{
	fragmentID = glCreateShader(GL_FRAGMENT_SHADER);
	char* source_code = extractFile(fragmentPath);
	glShaderSource(fragmentID, 1, &source_code, NULL);
	glCompileShader(fragmentID);

	GLint success;
	glGetShaderiv(fragmentID, GL_COMPILE_STATUS, &success);
	if (!success) {
		GLint logLength;
		glGetShaderiv(fragmentID, GL_INFO_LOG_LENGTH, &logLength);
		char* infoLog = new char[logLength];
		glGetShaderInfoLog(fragmentID, logLength, &logLength, infoLog);
		std::cerr << "Fragment Compilation Failed: " << infoLog << std::endl;
		delete[] infoLog;
	}
}
void Shader::compileShaders()
{
	glCompileShader(vertexID);
	glCompileShader(fragmentID);
}

void Shader::linkProgram()
{
	programID = glCreateProgram();
	glAttachShader(programID, vertexID);
	glAttachShader(programID, fragmentID);
	glLinkProgram(programID);
	glDeleteShader(vertexID);
	glDeleteShader(fragmentID);
}

void Shader::bind()
{
	glUseProgram(programID);
}

void Shader::unbind()
{
	glUseProgram(0);
}