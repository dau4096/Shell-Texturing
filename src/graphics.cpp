/* graphics.cpp */
#include <stb_image.h>
#include <stb_image_write.h>

#include "includes.h"
#include "global.h"
#include "utils.h"
#include "noise.h"
#include "physics.h"



namespace uniforms {

//Uniforms; [Many overloads]
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, bool value) {
	GLuint location = glGetUniformLocation(shaderProgram, uniformName);
	if (location >= 0) {
		glUniform1i(location, value);
	}
}
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, size_t value) {
	GLuint location = glGetUniformLocation(shaderProgram, uniformName);
	if (location >= 0) {
		glUniform1i(location, value);
	}
}
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, unsigned int value) {bindUniformValue(shaderProgram, uniformName, size_t(value));}
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, int value) {
	GLuint location = glGetUniformLocation(shaderProgram, uniformName);
	if (location >= 0) {
		glUniform1i(location, value);
	}
}
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, float value) {
	GLuint location = glGetUniformLocation(shaderProgram, uniformName);
	if (location >= 0) {
		glUniform1f(location, value);
	}
}
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::ivec2 value) {
	GLuint location = glGetUniformLocation(shaderProgram, uniformName);
	if (location >= 0) {
		glUniform2i(location, value.x, value.y);
	}
}
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::vec2 value) {
	GLuint location = glGetUniformLocation(shaderProgram, uniformName);
	if (location >= 0) {
		glUniform2f(location, value.x, value.y);
	}
}
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::ivec3 value) {
	GLuint location = glGetUniformLocation(shaderProgram, uniformName);
	if (location >= 0) {
		glUniform3i(location, value.x, value.y, value.z);
	}
}
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::vec3 value) {
	GLuint location = glGetUniformLocation(shaderProgram, uniformName);
	if (location >= 0) {
		glUniform3f(location, value.x, value.y, value.z);
	}
}
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::ivec4 value) {
	GLuint location = glGetUniformLocation(shaderProgram, uniformName);
	if (location >= 0) {
		glUniform4i(location, value.x, value.y, value.z, value.w);
	}
}
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::vec4 value) {
	GLuint location = glGetUniformLocation(shaderProgram, uniformName);
	if (location >= 0) {
		glUniform4f(location, value.x, value.y, value.z, value.w);
	}
}
inline void bindUniformValue(GLuint shaderProgram, const GLchar* uniformName, glm::mat4& value) {
	GLuint location = glGetUniformLocation(shaderProgram, uniformName);
	if (location >= 0) {
		glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value));
	}
}

}


namespace graphics {

GLFWwindow* initializeWindow(int width, int height, const char* title) {
#ifdef X11
	glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif
	if (!glfwInit()) {
		utils::raise("Failed to initialize GLFW");
		return nullptr;
	}


	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);  // Set OpenGL major version
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);  // Set OpenGL minor version
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);  // Use Core profile


	GLFWwindow* Window = glfwCreateWindow(width, height, title, NULL, NULL);
	if (!Window) {
		glfwTerminate();
		utils::raise("Failed to create GLFW window");
		return nullptr;
	}
	glfwMakeContextCurrent(Window);

	if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
		utils::raise("Failed to initialize GLAD.");
		glfwDestroyWindow(Window);
		glfwTerminate();
		return nullptr;
	}

	//glfwSetInputMode(Window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	return Window;
}


static unsigned int lineNumberAt(const std::string& s, size_t pos) {
	//Find [#line] number from position
	return std::count(s.begin(), s.begin() + pos, '\n');
}

std::string preprocessIncludes(const std::string& source, const std::string& currentFile) {
	std::regex includeRegex(R"(^\s*#include\s*<([^>]+)>)", std::regex_constants::multiline);

	std::string result;
	std::sregex_iterator it(source.begin(), source.end(), includeRegex);
	std::sregex_iterator end;

	size_t lastPos = 0;
	for (; it!=end; it++) {
		const std::smatch& match = *it;

		//Copy text before include
		result.append(source.substr(lastPos, match.position() - lastPos));

		std::string includeFile = match[1].str();
		std::string includePath = "src/shaders/" + includeFile + ".glsl";

		std::string includedSource = utils::readFile(includePath);

		unsigned int includeLine = lineNumberAt(source, match.position());

	#ifdef NO_LINE_GLSL_DIRECTIVES
		result += includedSource + "\n";
	#else
		result += "#line 1 \"src/shaders/"+includeFile+".glsl\"\n"+includedSource+"\n"+"#line "+std::to_string(includeLine+1u)+" \""+currentFile+"\"\n";
	#endif

		lastPos = match.position() + match.length();
	}

	// Append remaining source
	result.append(source.substr(lastPos));

	return result;
}


GLuint compileShader(GLenum shaderType, string filePath) {
	std::string source = utils::readFile(filePath);
	source = preprocessIncludes(source, filePath);
	const char* src = source.c_str();

	//Create a shader id
	GLuint shader = glCreateShader(shaderType);
	if (shader == 0) {
		utils::raise("Error: Failed to create shader.");
		return 0;
	}

	//Attach the shader src
	glShaderSource(shader, 1, &src, nullptr);
	glCompileShader(shader);
	

	//Errorcheck
	GLint success;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (!success) {
		if (!utils::isConsoleVisible()) {
			utils::showConsole();
		}
		char infolog[512];
		glGetShaderInfoLog(shader, 512, nullptr, infolog);
		utils::raise("Error: Shader compilation failed;\n" + string(infolog));
	}

	return shader;
}


GLuint createShaderProgram(std::string name, bool hasVertexSource=true) {
	GLuint vertexShader;
	if (hasVertexSource) {
		vertexShader = compileShader(GL_VERTEX_SHADER, "src/shaders/"+ name +".vert");
	} else {
		vertexShader = compileShader(GL_VERTEX_SHADER, "src/shaders/generic.vert");
	}
	GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, "src/shaders/"+ name +".frag");

	GLuint shaderProgram = glCreateProgram();
	glAttachShader(shaderProgram, vertexShader);
	glAttachShader(shaderProgram, fragmentShader);
	glLinkProgram(shaderProgram);

	GLint success;
	glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
	if (!success) {
		if (!utils::isConsoleVisible()) {
			utils::showConsole();
		}
		char infolog[512];
		glGetProgramInfoLog(shaderProgram, 512, nullptr, infolog);
		utils::raise("Error: Program linking failed;\n" + string(infolog));
	}

	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	return shaderProgram;
}



GLuint createComputeShader(std::string compShaderName) {
	GLuint computeShader = compileShader(GL_COMPUTE_SHADER, "src/shaders/" + compShaderName + ".comp");

	GLuint shaderProgram = glCreateProgram();
	glAttachShader(shaderProgram, computeShader);
	glLinkProgram(shaderProgram);

	GLint success;
	glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
	if (!success) {
		if (!utils::isConsoleVisible()) {
			utils::showConsole();
		}
		char infolog[512];
		glGetProgramInfoLog(shaderProgram, 512, nullptr, infolog);
		utils::raise("Error: Compute shader program linking failed:\n" + std::string(infolog));
	}

	glDeleteShader(computeShader);

	return shaderProgram;
}



static glm::mat4 getModelMat4(glm::vec3 pos, glm::vec3 rot, glm::vec3 scale) {
	glm::mat4 translationMat = glm::mat4(
		1.0f, 	0.0f, 	0.0f, 	pos.x,
		0.0f, 	1.0f, 	0.0f, 	pos.y,
		0.0f, 	0.0f, 	1.0f, 	pos.z,
		0.0f, 	0.0f, 	0.0f, 	1.0f
	);

	float sx = sin(rot.x), cx = cos(rot.x);
	float sy = sin(rot.y), cy = cos(rot.y);
	float sz = sin(rot.z), cz = cos(rot.z);
	glm::mat4 rotationMat = glm::mat4(
		cy*cz, cy*sz, -sy, 0.0f,
		sx*sy*cz-cx*sz, sx*sy*sz+cx*cz, sx*cy, 0.0f,
		cx*sy*cz+sx*sz, cx*sy*sz-sx*cz, cx*cy, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f
	);

	glm::mat4 scaleMat = glm::mat4(
		scale.x,	0.0f, 		0.0f,		0.0f, 
		0.0f, 		scale.y,	0.0f, 		0.0f, 
		0.0f, 		0.0f, 		scale.z,	0.0f, 
		0.0f, 		0.0f, 		0.0f, 		1.0f
	);

	return rotationMat * scaleMat * translationMat;
}




static inline glm::mat4 projectionMatrix() {
	float aspectRatio = float(currentRenderResolution.x) / float(currentRenderResolution.y);
	verticalFOV = 2 * atan(tan(camera.FOV * 0.5f) * (float(currentRenderResolution.y) / float(currentRenderResolution.x)));
	return glm::perspective(verticalFOV, aspectRatio, camera.nearZ, camera.farZ);
}

static inline glm::mat4 viewMatrix() {
	glm::vec3 forward = glm::vec3(
		sin(camera.viewAngle.x)*cos(camera.viewAngle.y),
		cos(camera.viewAngle.x)*cos(camera.viewAngle.y),
		sin(camera.viewAngle.y)
	);
	if constexpr (dev::SHOW_VALUES) {utils::print(forward);}

	return glm::lookAt(camera.position, camera.position + forward, glm::vec3(0.0f, 0.0f, 1.0f));
}


void APIENTRY openGLErrorCallback(
		GLenum source,
		GLenum type, GLuint id,
		GLenum severity,
		GLsizei length, const GLchar* message,
		const void* userParam
	) {
	/*
	Nicely formatted callback from;
	[https://learnopengl.com/In-Practice/Debugging]
	*/
	if(id == 131169 || id == 131185 || id == 131218 || id == 131204) {return;}

	std::cout << "---------------" << std::endl << "Debug message (" << id << ") | " << message << std::endl;

	switch (source)
	{
		case GL_DEBUG_SOURCE_API:             {std::cout << "Source: API"; break;}
		case GL_DEBUG_SOURCE_WINDOW_SYSTEM:   {std::cout << "Source: Window System"; break;}
		case GL_DEBUG_SOURCE_SHADER_COMPILER: {std::cout << "Source: Shader Compiler"; break;}
		case GL_DEBUG_SOURCE_THIRD_PARTY:     {std::cout << "Source: Third Party"; break;}
		case GL_DEBUG_SOURCE_APPLICATION:     {std::cout << "Source: Application"; break;}
		case GL_DEBUG_SOURCE_OTHER:           {std::cout << "Source: Other"; break;}
	} std::cout << std::endl;

	switch (type)
	{
		case GL_DEBUG_TYPE_ERROR:               {std::cout << "Type: Error"; break;}
		case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: {std::cout << "Type: Deprecated Behaviour"; break;}
		case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:  {std::cout << "Type: Undefined Behaviour"; break;} 
		case GL_DEBUG_TYPE_PORTABILITY:         {std::cout << "Type: Portability"; break;}
		case GL_DEBUG_TYPE_PERFORMANCE:         {std::cout << "Type: Performance"; break;}
		case GL_DEBUG_TYPE_MARKER:              {std::cout << "Type: Marker"; break;}
		case GL_DEBUG_TYPE_PUSH_GROUP:          {std::cout << "Type: Push Group"; break;}
		case GL_DEBUG_TYPE_POP_GROUP:           {std::cout << "Type: Pop Group"; break;}
		case GL_DEBUG_TYPE_OTHER:               {std::cout << "Type: Other"; break;}
	} std::cout << std::endl;
	
	switch (severity)
	{
		case GL_DEBUG_SEVERITY_HIGH:         {std::cout << "Severity: high"; break;}
		case GL_DEBUG_SEVERITY_MEDIUM:       {std::cout << "Severity: medium"; break;}
		case GL_DEBUG_SEVERITY_LOW:          {std::cout << "Severity: low"; break;}
		case GL_DEBUG_SEVERITY_NOTIFICATION: {std::cout << "Severity: notification"; break;}
	} std::cout << std::endl;
	std::cout << std::endl;

	utils::pause();
}




GLuint createGLImage2D(glm::ivec2 resolution, GLint internalFormat=GL_RGBA32F, GLint samplingType=GL_NEAREST, GLint edgeSampling=GL_REPEAT) {
	GLuint textureID;
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);

	glTexStorage2D(GL_TEXTURE_2D, 1, internalFormat, resolution.x, resolution.y);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, samplingType);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, samplingType);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, edgeSampling);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, edgeSampling);

	glBindTexture(GL_TEXTURE_2D, 0);

	return textureID;
}


GLuint createGLTexture2D(
	const glm::ivec2 resolution, std::vector<unsigned char>& data,
	GLint internalFormat=GL_RGBA32F, GLint externalFormat=GL_RGBA,
	GLint samplingType=GL_NEAREST, GLint edgeSampling=GL_CLAMP_TO_EDGE
) {
	GLuint textureID;
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);

	glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, resolution.x, resolution.y, 0, externalFormat, GL_UNSIGNED_BYTE, data.data());

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, samplingType);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, samplingType);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, edgeSampling);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, edgeSampling);

	glBindTexture(GL_TEXTURE_2D, 0);

	return textureID;
}




GLuint createShaderStorageBufferObject(int binding, size_t bufferSize=0, GLuint glType=GL_DYNAMIC_DRAW) {
	GLuint SSBO;
	glGenBuffers(1, &SSBO);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, SSBO);
	glBufferData(GL_SHADER_STORAGE_BUFFER, bufferSize, nullptr, glType);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding, SSBO);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

	return SSBO;
}

template<typename T>
void updateShaderStorageBufferObject(
	GLuint SSBO,
	T* data,
	size_t count
) {
	size_t size = sizeof(T) * count;

	if (count > 0) {
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, SSBO);
		glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, size, data);
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
	}
}




void saveScreenshot(const std::string dir, const std::string filename) {
	std::vector<unsigned char> pixels(currentRenderResolution.x * currentRenderResolution.y * 3);

	glBindTexture(GL_TEXTURE_2D, GLIndex::frameAlbedoComponent);
	glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	glBindTexture(GL_TEXTURE_2D, 0);

	stbi_flip_vertically_on_write(true);

	std::filesystem::path dirName = std::filesystem::path("screenshots") / dir;
	std::filesystem::create_directories(dirName);

	std::filesystem::path imagePath = dirName / (filename + ".png");

	stbi_write_png(
		imagePath.string().c_str(),
		currentRenderResolution.x, currentRenderResolution.y,
		3, pixels.data(), currentRenderResolution.x*3
	);


	std::cout << "Successfully saved image as : [" << imagePath << "]" << std::endl;
}




void createSamplesDataset() {
	unsigned int datasetIdx = 0u;

	ringCount = static_cast<int>(sqrt(constants::NUMBER_OF_SAMPLES) / 1.5f);
	samplesDataset[datasetIdx++].direction = glm::vec3(0.0f, 0.0f, 1.0f); //Add top Sample.
	float sumSineThetaI = 0.0f; //Find Σ[sin(Θi)]
	for (int ringIdx = 1; ringIdx <= ringCount; ringIdx++) {
		float t = ringIdx / static_cast<float>(ringCount);
		float thetaI = pow(t, 1.2f) * (constants::PI / 2.0f);
		sumSineThetaI += sin(thetaI);
	}

	float K = (constants::NUMBER_OF_SAMPLES - 1) / sumSineThetaI;
	std::vector<int> ringCounts = std::vector<int>(ringCount);

	int total = 1;
	for (int ringIdx=1; ringIdx<=ringCount; ringIdx++) {
		float t = ringIdx / static_cast<float>(ringCount);
		float thetaI = pow(t, 1.2f) * (constants::PI / 2.0f);
		int nI = static_cast<int>(round(K * sin(thetaI)));
		nI = std::max(nI, 3);
		ringCounts[ringIdx - 1] = nI; //Store to be referenced later.
		total += nI;
	}

	while (total < constants::NUMBER_OF_SAMPLES) {
		ringCounts.back()++; //Add more vertices to the biggest ring until it matches NUMBER_OF_SAMPLES
		total++;
	}
	while (total > constants::NUMBER_OF_SAMPLES) {
		if (ringCounts.back() > 3) {
			ringCounts.back()--;
			total--;
		} else {
			break;
		}
	}

	for (int ringIdx=1; ringIdx<=ringCount; ringIdx++) {
		float t = ringIdx / static_cast<float>(ringCount);
		float thetaI = pow(t, 1.2f) * (constants::PI / 2.0f);
		int nI = ringCounts[ringIdx - 1];

		float z = cos(thetaI);
		float rC = sin(thetaI);

		for (int ptIdx=0; ptIdx<nI; ptIdx++) {
			float phi = constants::PI2 * ptIdx / static_cast<float>(nI);

			samplesDataset[datasetIdx++].direction = glm::normalize(glm::vec3(
				rC * cos(phi), rC * sin(phi), z
			));
		}
	}

	//Add to ring dataset.
	int offset = 0;
	for (int count : ringCounts) {
		ringDataset.push_back(glm::ivec2(
			count, offset //Number of samples in this ring, offset
		));
		offset += count;
	}
}


void createSamplesEBO() {
	//Indices buffer (EBO)
	glGenBuffers(1, &GLIndex::sampleEBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, GLIndex::sampleEBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sampleIndices.size() * sizeof(uint32_t), sampleIndices.data(), GL_STATIC_DRAW);

	//VAO to contain EBO.
	glGenVertexArrays(1, &GLIndex::sampleVAO);
	glBindVertexArray(GLIndex::sampleVAO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, GLIndex::sampleEBO);
	glBindVertexArray(0);
}


void stitchRings(
	int offsetA, int nA,
	int offsetB, int nB,
	std::vector<int>& indices
) {
	int i = 0; //A index
	int j = 0; //B index

	while ((i < nA) || (j < nB)) {
		float tA = (i + 1) / static_cast<float>(nA);
		float tB = (j + 1) / static_cast<float>(nB);

		int a0 = offsetA + (i % nA);
		int a1 = offsetA + ((i + 1) % nA);

		int b0 = offsetB + (j % nB);
		int b1 = offsetB + ((j + 1) % nB);

		if (tA < tB) {
			//Triangle A was closer.
			indices.push_back(a0+1);
			indices.push_back(b0+1);
			indices.push_back(a1+1);
			i++;
		} else {
			//Triangle B was closer.
			indices.push_back(a0+1);
			indices.push_back(b0+1);
			indices.push_back(b1+1);
			j++;
		}
	}
}

void createSamplesIndices() {
	sampleIndices.clear();

	//For ring 0 (Uses top vertex.)
	for (int i=0; i<ringDataset[0].x; i++) {
		int next = (i + 1) % ringDataset[0].x;

		sampleIndices.push_back(0); //Top vertex.
		sampleIndices.push_back(1 + next);
		sampleIndices.push_back(1 + i);
	}


	//For all other rings.
	for (int r=0; r<ringDataset.size()-1; r++) {
		int nA = ringDataset[r].x;
		int offsetA = ringDataset[r].y;

		int nB = ringDataset[r+1].x;
		int offsetB = ringDataset[r+1].y;

		//Get indices for this ring pair.
		stitchRings(
			offsetA, nA,
			offsetB, nB,
			sampleIndices
		);

		//Fill the gap.
		sampleIndices.push_back(offsetA);
		sampleIndices.push_back(offsetA+nA);
		sampleIndices.push_back(offsetB);
	}


	//Close the final triangle of the final layer.
	int r = ringDataset.size()-1;
	glm::ivec2 A = ringDataset[r]; //Last ring
	glm::ivec2 B = ringDataset[r-1]; //2nd-last ring.

	int aLast = A.y + ((A.x - 1) % A.x);
	int aFirst = A.y;

	int bLast = B.y + ((B.x - 1) % B.x);
	int bFirst = B.y;

	sampleIndices.push_back(aLast);
	sampleIndices.push_back(bLast);
	sampleIndices.push_back(aFirst);

	//Later.
	for (int index=1; index<=A.x; index++) {
		//For all samples in the final ring, join to a fake pseudo-sample in a cone shape.
		sampleIndices.push_back(A.y + index);
		sampleIndices.push_back(A.y + (index+1 % A.x));
		sampleIndices.push_back(sampleIndices.size()); //Fake vertex.
	}
	//Final triangle to close off the lower cone.
	sampleIndices.push_back(A.y + 1);
	sampleIndices.push_back(A.y + A.x);
	sampleIndices.push_back(sampleIndices.size());


	createSamplesEBO();
}





std::vector<glm::vec3> terrainVertexArray;
std::vector<glm::vec3> terrainNormalArray;
std::vector<glm::vec3> waterVertexArray;

void generateGrid(int n) {
	terrainVertexArray.clear();     	terrainNormalArray.clear();
	terrainVertexArray.reserve(n*n);	terrainNormalArray.reserve(n*n);

	float step = 2.0f / float(n-1);

	for (int y=0; y<n; y++) {
		for (int x=0; x<n; x++) {
			float posX = -1.0f + (x * step);
			float posY = -1.0f + (y * step);


			glm::vec2 position2D = glm::vec2(posX, posY);
			glm::vec2 noisePos = position2D * constants::SCALE.x * constants::NOISE_FREQ;
			terrainVertexArray.emplace_back(glm::vec3(
				position2D, (noise::heightFunction(noisePos) * constants::SCALE.y)
			));
			terrainNormalArray.emplace_back(noise::computeNormal(noisePos, 0.5f));
		}
	}
}


void generateGridIndices(int n, std::vector<GLuint>* indices, GLuint baseVertex) {
	for (int y=0; y<(n-1); y++) {
		for (int x=0; x<(n-1); x++) {
			GLuint i0 = baseVertex + ((y * n) + x);
			GLuint i1 = baseVertex + ((y * n) + x + 1);
			GLuint i2 = baseVertex + (((y + 1) * n) + x);
			GLuint i3 = baseVertex + (((y + 1) * n) + x + 1);

			//T1
			indices->emplace_back(i0);
			indices->emplace_back(i1);
			indices->emplace_back(i2);

			//T2
			indices->emplace_back(i1);
			indices->emplace_back(i3);
			indices->emplace_back(i2);
		}
	}
}




#define GET_VALUE_POS(WHAT, X, Y) WHAT[(int)((X+constants::SCALE.x)*2 + ((Y+constants::SCALE.x)*2*constants::GRID_WIDTH))]
float getHeightValueForPosition(const glm::vec2 position2D) {
	glm::vec2 p2D = glm::clamp(position2D, -constants::GRID_WIDTH/2.0f, constants::GRID_WIDTH/2.0f);
	float LL = GET_VALUE_POS(terrainVertexArray, floor(p2D.x), floor(p2D.y)).z;
	float LU = GET_VALUE_POS(terrainVertexArray, floor(p2D.x), ceil(p2D.y)).z;
	float UL = GET_VALUE_POS(terrainVertexArray, ceil(p2D.x), floor(p2D.y)).z;
	float UU = GET_VALUE_POS(terrainVertexArray, ceil(p2D.x), ceil(p2D.y)).z;

	return glm::mix(
		glm::mix(LL, UL, glm::fract(p2D.x)),
		glm::mix(LU, UU, glm::fract(p2D.x)),
		glm::fract(p2D.y)
	);
}
glm::vec3 getNormalValueForPosition(const glm::vec2 position2D) {
	glm::vec2 p2D = glm::clamp(position2D, -constants::GRID_WIDTH/2.0f, constants::GRID_WIDTH/2.0f);
	glm::vec3 LL = GET_VALUE_POS(terrainNormalArray, floor(p2D.x), floor(p2D.y));
	glm::vec3 LU = GET_VALUE_POS(terrainNormalArray, floor(p2D.x), ceil(p2D.y));
	glm::vec3 UL = GET_VALUE_POS(terrainNormalArray, ceil(p2D.x), floor(p2D.y));
	glm::vec3 UU = GET_VALUE_POS(terrainNormalArray, ceil(p2D.x), ceil(p2D.y));

	return glm::mix(
		glm::mix(LL, UL, glm::fract(p2D.x)),
		glm::mix(LU, UU, glm::fract(p2D.x)),
		glm::fract(p2D.y)
	);
}




std::vector<unsigned char> grassHeights;
void saveMap(const std::string filename, const float minimum=-2.5f, const float maximum=2.5f) {
	std::vector<unsigned char> terrain(constants::GRID_WIDTH * constants::GRID_WIDTH * 3);
	std::vector<unsigned char> normals(constants::GRID_WIDTH * constants::GRID_WIDTH * 3);

	//Terrain data
	unsigned int idx = 0u;
	float maxV = -1.0, minV=1.0;
	for (const glm::vec3& vertex : terrainVertexArray) {

	#ifdef GENERATE_NEW_MAP
		float h = clamp((noise::heightFunction(glm::vec2(vertex)) - minimum) / (maximum - minimum), 0.0f, 1.0f);
		unsigned char hChar = (unsigned char)(h * 255.0f);
		terrain[(idx*3u) + 0u] = hChar; //Red   / Terrain height
		terrain[(idx*3u) + 1u] = (hChar<=0x4Fu) ? 0x00u : 0xFFu; //Green / Length of Grass
		terrain[(idx*3u) + 2u] = (hChar<=0x5Fu) ? 0x4Fu : 0x00u; //Blue  / Height of Water
	#else
		//Terrain height;
		float h = clamp((vertex.z - minimum) / (maximum - minimum), 0.0f, 1.0f);
		unsigned char hChar = (unsigned char)(h * 255.0f);

		//Grass length;
		unsigned char gChar = grassHeights[idx];

		//Water height;
		unsigned char wChar = 0x00u;

		terrain[(idx*3u) + 0u] = hChar; //Red   / Terrain height
		terrain[(idx*3u) + 1u] = gChar; //Green / Length of Grass
		terrain[(idx*3u) + 2u] = wChar; //Blue  / Height of Water
	#endif
		maxV = glm::max(maxV, vertex.z);
		minV = glm::min(minV, vertex.z);
		idx++;
	}

	//Normals
	idx = 0u;
	for (const glm::vec3& normal : terrainNormalArray) {
		normals[(idx*3u) + 0u] = (char)(glm::clamp((normal.x + 1.0f) * 128.0f, 0.0f, 255.0f)); //Red   / X
		normals[(idx*3u) + 1u] = (char)(glm::clamp((normal.y + 1.0f) * 128.0f, 0.0f, 255.0f)); //Green / Y (up)
		normals[(idx*3u) + 2u] = (char)(glm::clamp((normal.z + 1.0f) * 128.0f, 0.0f, 255.0f)); //Blue  / Z
		idx++;
	}


	std::filesystem::path dirName = std::filesystem::path("textures") / "maps";
	std::filesystem::create_directories(dirName);

	std::filesystem::path terrainImagePath = dirName / (filename + ".terrain.png");
	stbi_write_png(
		terrainImagePath.string().c_str(),
		constants::GRID_WIDTH, constants::GRID_WIDTH,
		3, terrain.data(), constants::GRID_WIDTH*3
	);

	std::filesystem::path normalsImagePath = dirName / (filename + ".normals.png");
	stbi_write_png(
		normalsImagePath.string().c_str(),
		constants::GRID_WIDTH, constants::GRID_WIDTH,
		3, normals.data(), constants::GRID_WIDTH*3
	);


	std::cout << "Successfully saved image as : [" << terrainImagePath << "]" << std::endl;
}


void loadMap(const std::string filename, const float minimum=-2.5f, const float maximum=2.5f) {
	unsigned int n = constants::GRID_WIDTH*constants::GRID_WIDTH;
	terrainVertexArray.clear();     	terrainNormalArray.clear();
	terrainVertexArray.reserve(n);	terrainNormalArray.reserve(n);

	std::filesystem::path terrainImagePath = std::filesystem::path("textures") / "maps" / (filename + ".terrain.png");
	int width, height, channels;
	unsigned char* mapData = stbi_load(
		terrainImagePath.string().c_str(),
		&width, &height,
		&channels, 3
	);

	if (!mapData) {
		std::cerr << "Failed to load map data : " << stbi_failure_reason() << std::endl;
		return;	
	}


	std::filesystem::path normalsImagePath = std::filesystem::path("textures") / "maps" / (filename + ".normals.png");
	unsigned char* normalsData = stbi_load(
		normalsImagePath.string().c_str(),
		&width, &height,
		&channels, 3
	);

	if (!normalsData) {
		std::cerr << "Failed to load normals data : " << stbi_failure_reason() << std::endl;
		return;	
	}

	float scale = 1.0f;

	grassHeights.clear(); grassHeights.reserve(n);

	int w = std::min(constants::GRID_WIDTH, width);
	int h = std::min(constants::GRID_WIDTH, height);
	for (unsigned int y=0u; y<h; y++) {
		float tY = (float)(y) / (float)(h);
		for (unsigned int x=0u; x<w; x++) {
			float tX = (float)(x) / (float)(w);

			unsigned int idx = (y * constants::GRID_WIDTH) + x;
			unsigned char* tPTR = mapData + (idx * 3);
			unsigned char* nPTR = normalsData + (idx * 3);

			//Terrain data (height/normals)
			glm::vec3 t = glm::vec3(
			    -1.0f + 2.0f * tX,
			    -1.0f + 2.0f * tY,
				(((float)(*tPTR) / 255.0f) * (maximum - minimum) + minimum)
			);
			terrainVertexArray.emplace_back(t);
			terrainNormalArray.emplace_back(glm::vec3(
				((float)(*nPTR)/128.0f)-1.0f,     //X
				((float)(*(nPTR+1))/128.0f)-1.0f, //Y
				((float)(*(nPTR+2))/128.0f)-1.0f  //Z
			));


			//Grass length;
			grassHeights.emplace_back(*(tPTR+1)); //Just add to the dataset as 0-255 value

			//Water height;
			glm::vec3 w = glm::vec3(
			    -1.0f + 2.0f * tX,
			    -1.0f + 2.0f * tY,
				(((float)(*(tPTR+2)) / 255.0f) * (maximum - minimum) + minimum)
			);
			waterVertexArray.emplace_back(w);
		}
	}

	stbi_image_free(mapData);
	stbi_image_free(normalsData);


	GLIndex::grassHeightTexture = createGLTexture2D(
		glm::ivec2(constants::GRID_WIDTH, constants::GRID_WIDTH), grassHeights,
		GL_R8, GL_RED, GL_LINEAR, GL_CLAMP_TO_EDGE
	);
}




GLuint getVAO(std::vector<glm::vec3>& inVertices, unsigned int* numIndicesPtr, glm::vec3* inNormals=nullptr) {
	bool hasNormals = (inNormals != nullptr);
	unsigned int stride = ((hasNormals) ? 6 : 3);

	std::vector<float> vertices; vertices.reserve(inVertices.size()*stride);
	std::vector<GLuint> indices;

	for (int vIdx=0; vIdx<inVertices.size(); vIdx++) {
		glm::vec3 position = inVertices[vIdx];

		//Position - Z as base layer height.
		vertices.emplace_back(position.x * constants::SCALE.x);
		vertices.emplace_back(position.y * constants::SCALE.x);
		vertices.emplace_back(position.z);

		if (hasNormals) {
			//Normal
			glm::vec3 normal = glm::normalize(*(inNormals + vIdx));
			vertices.emplace_back(normal.x);
			vertices.emplace_back(normal.y);
			vertices.emplace_back(normal.z);
		}
	}
	generateGridIndices(constants::GRID_WIDTH, &indices, 0);


	//Create VAO
	GLuint VAO;
	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);

	//Create VBO
	GLuint layerVBO;
	glGenBuffers(1, &layerVBO);
	glBindBuffer(GL_ARRAY_BUFFER, layerVBO);

	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

	//Create EBO
	GLuint EBO;
	glGenBuffers(1, &EBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

	glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

	//Define position
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	if (hasNormals) {
		//Define normal
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride * sizeof(float), (void*)(3 * sizeof(float)));
		glEnableVertexAttribArray(1);
	}

	glBindVertexArray(0);

	*numIndicesPtr = indices.size();

	return VAO;
}


GLuint allDrawBuffers[3] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
GLuint createEnvironmentFBO(glm::uvec2 resolution) {
	GLuint FBO;
	glGenFramebuffers(1, &FBO);
	glBindFramebuffer(GL_FRAMEBUFFER, FBO);

	//Albedo
	glGenTextures(1, &GLIndex::frameAlbedoComponent);
	glBindTexture(GL_TEXTURE_2D, GLIndex::frameAlbedoComponent);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, resolution.x, resolution.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, GLIndex::frameAlbedoComponent, 0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	//Depth
	glGenTextures(1, &GLIndex::frameDepthComponent);
	glBindTexture(GL_TEXTURE_2D, GLIndex::frameDepthComponent);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, resolution.x, resolution.y, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, GLIndex::frameDepthComponent, 0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	
	GLenum drawBuffers[] = { GL_COLOR_ATTACHMENT0 };
	glDrawBuffers(1, drawBuffers);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		utils::raise("Environment FBO incomplete!");
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	return FBO;
}





void updateAtmosphereComputeShader(const glm::vec3 sunDirection=display::SUN_DIRECTION) {
	const glm::uvec3 ATMOSPHERE_LOCAL_SIZE = glm::uvec3(32, 1, 1);
	glUseProgram(GLIndex::atmosphereShader);
	uniforms::bindUniformValue(GLIndex::atmosphereShader, "sunDirection", sunDirection);
	uniforms::bindUniformValue(GLIndex::atmosphereShader, "numberOfRings", ringCount);
	glDispatchCompute(
		(constants::NUMBER_OF_SAMPLES + ATMOSPHERE_LOCAL_SIZE.x - 1) / ATMOSPHERE_LOCAL_SIZE.x,
		1, 1
	);
}



void prepareOpenGL(const glm::vec3 sunDirection=display::SUN_DIRECTION) {
	//Load the map
	graphics::loadMap("secondary");

	//OpenGL setup;
	GLIndex::shellVAO = graphics::getVAO(terrainVertexArray, &GLIndex::numTerrainIndices, terrainNormalArray.data());
	GLIndex::waterVAO = graphics::getVAO(waterVertexArray, &GLIndex::numWaterIndices);

	//Shaders
	GLIndex::shellShader = graphics::createShaderProgram("shell", true);
	GLIndex::waterShader = graphics::createShaderProgram("water", true);
	GLIndex::cloudShader = graphics::createShaderProgram("clouds", true);
	GLIndex::skyShader = graphics::createShaderProgram("sky", true);
	GLIndex::displayShader = graphics::createShaderProgram("display", false); //No display.vert file
	GLIndex::atmosphereShader = graphics::createComputeShader("atmosphere");


	//Samples SSBO
	GLIndex::samplesSSBO = createShaderStorageBufferObject(
		0, sizeof(structs::Sample) * constants::NUMBER_OF_SAMPLES
	);
	createSamplesDataset();
	createSamplesIndices();
	updateShaderStorageBufferObject(GLIndex::samplesSSBO, samplesDataset, constants::NUMBER_OF_SAMPLES); //Must be dynamic, as it will change with time later.
	updateAtmosphereComputeShader(sunDirection); //Add colours.

	//RingData SSBO
	GLIndex::ringDataSSBO = createShaderStorageBufferObject(
		1, sizeof(glm::ivec2) * ringDataset.size()
	);
	updateShaderStorageBufferObject(GLIndex::ringDataSSBO, &(ringDataset[0]), ringDataset.size());


	//Z-Offsets SSBO
	GLIndex::shellOffsetSSBO = createShaderStorageBufferObject(
		2, sizeof(float) * constants::NUM_LAYERS
	);
	std::array<float, constants::NUM_LAYERS> offsets;
	for (unsigned int i=0u; i<constants::NUM_LAYERS; i++) {
		offsets[i] = glm::pow(
			float(i) / (float)(constants::NUM_LAYERS - 1),
			1.0f / constants::LAYER_HEIGHT_SCALING
		) * constants::MAX_HEIGHT;
	}
	updateShaderStorageBufferObject(GLIndex::shellOffsetSSBO, &(offsets[0]), offsets.size());


	GLIndex::frameFBO = createEnvironmentFBO(currentRenderResolution);


	//Depth and clear.
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glDepthMask(GL_TRUE);
	glClearDepth(1.0f);
	glClearColor(display::SKY_COLOUR.r, display::SKY_COLOUR.g, display::SKY_COLOUR.b, 1.0f);

	//Culling
	//glEnable(GL_CULL_FACE);
	//glCullFace(GL_BACK);

	//Alpha blending
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	

	//Debug settings
	glEnable(GL_DEBUG_OUTPUT);
	glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
	glDebugMessageCallback(openGLErrorCallback, nullptr);
	glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);

	utils::GLErrorcheck("Initialisation", true); //Old basic debugging
}




glm::mat4 getSkyModelMatrix() {
	return glm::scale(
		glm::translate(
			glm::mat4(1.0f), //Start with identity.
			camera.position //Inverse camera translation, to centre on camera.
		),
		glm::vec3(camera.farZ) //Scale it up to be very large.
	);
}


}




namespace frame {

void draw(const glm::vec3 sunDirection=display::SUN_DIRECTION) {
	glm::mat4 pMat = graphics::projectionMatrix();
	glm::mat4 vMat = graphics::viewMatrix();
	glm::mat4 cameraPVMmatrix = pMat * vMat; // * glm::mat4(1.0f); //Model is identity matrix. Commented out as the operation does nothing.
	glm::mat4 skyPVMmatrix = cameraPVMmatrix * graphics::getSkyModelMatrix(); //Uses scale & translation.

	graphics::updateAtmosphereComputeShader(sunDirection); //Update the sky values.

	//Update resolution & clear
	glBindFramebuffer(GL_FRAMEBUFFER, GLIndex::frameFBO); //Issue!
	glViewport(0, 0, currentRenderResolution.x, currentRenderResolution.y);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


	//Sky shader
	//Draws a hemisphere of triangles with interpolated colour.
	glUseProgram(GLIndex::skyShader);
	uniforms::bindUniformValue(GLIndex::skyShader, "pvmMatrix", skyPVMmatrix);
	uniforms::bindUniformValue(GLIndex::skyShader, "numberOfSamples", constants::NUMBER_OF_SAMPLES);
	glBindVertexArray(GLIndex::sampleVAO);
	glDrawElements(GL_TRIANGLES, sampleIndices.size(), GL_UNSIGNED_INT, 0);
	utils::GLErrorcheck("Sky Shader", true);



	//Shell Shader.
	//Shell-textured grass shader.
	glUseProgram(GLIndex::shellShader);
	//glEnable(GL_CULL_FACE);
	glEnable(GL_DEPTH_TEST);

	//Uniforms
	uniforms::bindUniformValue(GLIndex::shellShader, "pvmMatrix", cameraPVMmatrix);
	uniforms::bindUniformValue(GLIndex::shellShader, "maxHeight", (float)(constants::MAX_HEIGHT));
	uniforms::bindUniformValue(GLIndex::shellShader, "numLayers", constants::NUM_LAYERS);
	uniforms::bindUniformValue(GLIndex::shellShader, "cameraPosition", camera.position);
	uniforms::bindUniformValue(GLIndex::shellShader, "numberOfRings", ringCount);
	uniforms::bindUniformValue(GLIndex::shellShader, "frameNumber", frameNumber);
	uniforms::bindUniformValue(GLIndex::shellShader, "frameRate", display::MAX_FREQ);
	uniforms::bindUniformValue(GLIndex::shellShader, "sunDirection", sunDirection);
	uniforms::bindUniformValue(GLIndex::shellShader, "gridWidth", constants::GRID_WIDTH);

	glBindTextureUnit(0, GLIndex::grassHeightTexture);
	glBindVertexArray(GLIndex::shellVAO);
	glDrawElementsInstanced(
		GL_TRIANGLES, GLIndex::numTerrainIndices,
		GL_UNSIGNED_INT, nullptr,
		constants::NUM_LAYERS
	);
	utils::GLErrorcheck("Shell Shader", true);



	//Water Shader.
	glUseProgram(GLIndex::waterShader);

	//Uniforms
	uniforms::bindUniformValue(GLIndex::waterShader, "pvmMatrix", cameraPVMmatrix);
	uniforms::bindUniformValue(GLIndex::waterShader, "frameNumber", frameNumber);
	uniforms::bindUniformValue(GLIndex::waterShader, "frameRate", display::MAX_FREQ);
	uniforms::bindUniformValue(GLIndex::waterShader, "cameraPosition", camera.position);
	uniforms::bindUniformValue(GLIndex::waterShader, "numberOfRings", ringCount);

	glBindVertexArray(GLIndex::waterVAO);
	glDrawElements(GL_TRIANGLES, GLIndex::numWaterIndices, GL_UNSIGNED_INT, 0);
	utils::GLErrorcheck("Water Shader", true);
	//glDisable(GL_CULL_FACE);




	//Clouds shader
	//Renders flat plane of noise at fixed dist above camera to mimic clouds.
	glUseProgram(GLIndex::cloudShader);
	uniforms::bindUniformValue(GLIndex::cloudShader, "pvmMatrix", cameraPVMmatrix);
	uniforms::bindUniformValue(GLIndex::cloudShader, "cameraPosition", camera.position);
	uniforms::bindUniformValue(GLIndex::cloudShader, "frameNumber", frameNumber);
	uniforms::bindUniformValue(GLIndex::cloudShader, "frameRate", display::MAX_FREQ);
	uniforms::bindUniformValue(GLIndex::cloudShader, "cameraPosition", camera.position);
	uniforms::bindUniformValue(GLIndex::cloudShader, "numberOfRings", ringCount);

	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); //Uses vertices defined in vertex shader.
	utils::GLErrorcheck("Cloud Shader", true);


	//Return to default FBO
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glDisable(GL_DEPTH_TEST);
	glViewport(0, 0, currentWindowResolution.x, currentWindowResolution.y);


	glUseProgram(GLIndex::displayShader);
	glBindVertexArray(GLIndex::sampleVAO);
	glBindTextureUnit(0, GLIndex::frameAlbedoComponent);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);


	
	//Cleanup.
	glBindVertexArray(0);
	glUseProgram(0);

	utils::GLErrorcheck("Display Shader", true);
}

}