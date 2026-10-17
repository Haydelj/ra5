#pragma once
#include "stdafx.hpp"
#include "shader.hpp"
#include "lut.hpp"

//The inversion, negative to gamma 1 positive. Runs twice: in display.fs for the preview and
//here for the export, kept in sync by hand.

//what the scan reads where the positive is mid grey, until the roll's own is measured
//(measure_grey in roll.hpp): neutral, no film or scanner assumed. A full scale grey printed
//far too bright, so it's 4 stops of the positive down from that, film_gamma stops of scan each
const glm::vec3 default_grey(exp2f(-4.0f * film_gamma));

//the positive's exposure in stops, contrast doubles or halves the gamma at the ends, temp
//warms (red up, blue down), tint goes magenta (green down)
struct InvertSettings
{
	float exposure = 0.0f;
	float contrast = 0.0f;
	float temp = 0.0f;
	float tint = 0.0f;
	glm::vec3 grey = default_grey; //the roll's, measured, not a slider
};

//color is the scan, 0 to 1
glm::vec3 invert(glm::vec3 color, const InvertSettings& settings)
{
	//density relative to the roll's grey. the floor keeps a scan's black (the film holder,
	//clipped noise) off infinity
	glm::vec3 density = glm::log(settings.grey / glm::max(color, 1.0e-6f)) / logf(10.0f);
	//gamma 1 about grey, exposed. exposure comes first so contrast pivots on mid grey as
	//exposed, and its stops are scaled by the contrast
	glm::vec3 positive = glm::pow(glm::vec3(10.0f), density / film_gamma) * exp2f(settings.exposure);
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
	set_uniform(program, "grey", settings.grey);
	set_uniform(program, "film_gamma", film_gamma);
}
