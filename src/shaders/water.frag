/* water.frag */
#version 460 core

in vec3 fragPosition;
out vec4 fragColour;


uniform vec3 cameraPosition;
uniform int frameNumber;
uniform float frameRate;
uniform int numberOfRings;


//Pre-processor step replaces these with the entire contents of the files "constants.glsl" and "sample.glsl".
//Lets me share values/functions between shaders when necessary, without repeating their code.
#include <constants>
#define SAMPLE_FUNCS
#include <sample>


float fresnelSchlick(float cosTheta) {
    const float F0 = 0.02f;
    return F0 + (1.0f - F0) * pow(1.0f - clamp(cosTheta, 0.0f, 1.0f), 5.0f);
}


vec3 getGerstnerDisplacement(
    vec2 position, vec2 direction,
    float amplitude, float frequency,
    float time, float steepness
) {
    float phase = dot(position, direction * frequency) + time * WIND_SPEED/2.0f * frequency;

    float wave = sin(phase);
    float horizontal = cos(phase);

	float A = amplitude * WIND_STRENGTH;

	return vec3(
	    direction.x * horizontal * A * steepness,
	    direction.y * horizontal * A * steepness,
	    wave * A
	);
}

const float amplitudes[5] = {0.45f, 0.22f, 0.12f, 0.055f, 0.025f};
const float frequencies[5] = {0.65f, 1.3f, 2.7f, 5.5f, 11.0f};
const vec2 windDir = normalize(WIND_DIRECTION);
const vec2 directions[5] = {
	windDir,
	normalize(windDir + vec2( 0.2f,  0.1f)),
	normalize(windDir + vec2(-0.3f,  0.2f)),
	normalize(windDir + vec2( 0.1f, -0.3f)),
	normalize(windDir + vec2(-0.2f, -0.1f))
};

float getWaterValueForPosition(vec2 position, float time) {
	vec3 displacement = vec3(0.0f, 0.0f, 0.0f);
	for (uint i=0u; i<5u; i++) {
	    displacement += getGerstnerDisplacement(
	        position, directions[i],
	        amplitudes[i], frequencies[i],
	        time, 0.7f
	    );
	}
	return displacement.z;
}



vec3 getNormalForPosition(vec2 position, float time) {
    vec3 tangentX = vec3(1.0f, 0.0f, 0.0f);
    vec3 tangentY = vec3(0.0f, 1.0f, 0.0f);

    for (uint i=0u; i<5u; i++) {
        vec2 D = directions[i];
        float A = amplitudes[i] * WIND_STRENGTH;
        float k = frequencies[i];
        float Q = 0.7f;

        float phase = dot(position, D * k) + time * WIND_SPEED * k / 2.0f;
        float s = sin(phase);
        float c = cos(phase);
        float horizontal = Q * A * k * s;
        float vertical = A * k * c;

        tangentX += vec3(
            -D.x * D.x * horizontal,
            -D.x * D.y * horizontal,
             D.x * vertical
        );

        tangentY += vec3(
            -D.x * D.y * horizontal,
            -D.y * D.y * horizontal,
             D.y * vertical
        );
    }

    return normalize(cross(tangentX, tangentY));
}



void main() {
	vec3 normal = getNormalForPosition(fragPosition.xy, (frameNumber / frameRate));
	vec3 rayDir = normalize(fragPosition - cameraPosition);
	vec3 reflected = reflect(rayDir, normal);

	float fresnel = fresnelSchlick(
	    max(dot(-rayDir, normal), 0.0f)
	);
	vec3 reflectedColour = sampleHemisphere(reflected).colour; //Sample sky in that direction
	vec3 refractedColour = vec3(0.05f, 0.15f, 0.2f); // Eventually sample the scene beneath water.

	vec3 finalColour = mix(
	    refractedColour,
	    reflectedColour,
	    fresnel
	);
#ifdef HAS_WAVES
	fragColour = vec4(
		finalColour, 1.0f
	);

#ifdef DEBUG_WATER
	//Debugging with waves.
	//fragColour = vec4(getWaterValueForPosition(fragPosition.xy, (frameNumber / frameRate)), 0.0f, 0.0f, 1.0f);
	fragColour = vec4((normal.xyz/2.0f)+0.5f, 1.0f);
	return;
#endif
#else

#ifdef DEBUG_WATER
	//Debugging without waves
#endif
#endif
}