#pragma once
#include "stdafx.hpp"
#include "shader.hpp"
#include "lut.hpp"

//The inversion, negative to gamma 1 positive. Runs twice: in display.fs for the preview and
//here for the export, kept in sync by hand.

//the film base (D-min, the orange mask) as the scanner's raw channels read it: Portra 400's,
//the brightest part of each frame of the scans in input/, toward the thinnest frames since a
//frame's brightest part is never thinner than the base. 2.33 : 1 : 0.62, Vision3 50D reads
//the same ratio within a percent
const glm::vec3 film_base(0.42f, 0.18f, 0.11f);

//the positive's exposure in stops, contrast doubles or halves the gamma at the ends, temp
//warms (red up, blue down), tint goes magenta (green down)
struct InvertSettings
{
	float exposure = 0.0f;
	float contrast = 0.0f;
	float temp = 0.0f;
	float tint = 0.0f;
};

//color is the scan, 0 to 1
glm::vec3 invert(glm::vec3 color, const InvertSettings& settings)
{
	//dividing by the base takes the mask out and leaves the density above D-min. the floor
	//keeps a scan's black (the film holder, clipped noise) off infinity
	glm::vec3 above_base = film_base / glm::max(color, 1.0e-6f);
	//gamma 1 about the grey card, exposed. exposure comes first so contrast pivots on mid grey
	//as exposed, and its stops are scaled by the contrast
	glm::vec3 positive = glm::pow(above_base / powf(10.0f, grey_density), glm::vec3(1.0f / film_gamma)) * exp2f(settings.exposure);
	positive = 0.18f * glm::pow(positive, glm::vec3(exp2f(settings.contrast)));

	//gains on the scene-linear positive. temp moves red and blue half a stop each way per
	//unit, tint green half a stop
	return positive * glm::exp2(0.5f * glm::vec3(settings.temp, -settings.tint, -settings.temp));
}

//the same for display.fs
void set_invert(uint32_t program, const InvertSettings& settings)
{
	set_uniform(program, "exposure", settings.exposure);
	set_uniform(program, "contrast", settings.contrast);
	set_uniform(program, "temp", settings.temp);
	set_uniform(program, "tint", settings.tint);
	set_uniform(program, "film_base", film_base);
	set_uniform(program, "film_gamma", film_gamma);
	set_uniform(program, "grey_density", grey_density);
}
