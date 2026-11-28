#ifndef GRAPHICS_H
#define GRAPHICS_H

#include "includes.h"
#include "global.h"
#include "utils.h"


namespace uniforms {

//Uniforms; [Many overloads]
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, bool value);
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, size_t value);
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, int value);
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, float value);
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::ivec2 value);
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::vec2 value);
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::ivec3 value);
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::vec3 value);
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::ivec4 value);
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::vec4 value);
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::mat4& value);

}



namespace graphics {
	GLFWwindow* initializeWindow(int width, int height, const char* title);
	GLuint createShaderProgram(std::string name, bool hasVertexSource=true);

	GLuint createGLImage2D(size_t width, size_t height, GLint internalFormat=GL_RGBA32F, GLint samplingType=GL_NEAREST, GLint edgeSampling=GL_REPEAT);
	GLuint createEnvironmentFBO(glm::uvec2 resolution);

	GLuint getVAO();
	glm::mat4 getPVMMatrix();

	float getHeightValueForPosition(const glm::vec2 position2D);
	glm::vec3 getNormalValueForPosition(const glm::vec2 position2D);

	void saveMap(const std::string filename, const float minimum=-2.5f, const float maximum=2.5f);
	void loadMap(const std::string filename, const float minimum=-2.5f, const float maximum=2.5f);

	void saveScreenshot(const std::string dir, const std::string filename);

	void updateSamplesDataset(const glm::vec3 sunDirection=display::SUN_DIRECTION);

	void prepareOpenGL(const glm::vec3 sunDirection=display::SUN_DIRECTION);
}


namespace frame {

	void updateSSBOS();

	void draw(const glm::vec3 sunDirection=display::SUN_DIRECTION);

}

#endif
