/* water.vert */
#version 460 core

layout(location=0) in vec3 aPosition;
out vec3 fragPosition;
uniform mat4 pvmMatrix;

void main() {
	gl_Position = pvmMatrix * vec4(aPosition.xyz, 1.0f);
	fragPosition = aPosition.xyz;
}