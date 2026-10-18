#pragma once
#include "stdafx.hpp"
#include "shader.hpp"
#include "inverter.hpp"

//The inversion, negative to gamma 1 positive. Runs twice: in display.fs for the preview and
//here for the export, kept in sync by hand.

//The film's contrast, which invert() undoes so the positive comes out scene linear, and each
//paper redoes at its own (Inverter::negative_gamma), so any film prints on any paper. Not
//measurable from the roll's grey, so it's stated: colour negatives scan near their 0.6, B&W
//ones higher, about 0.9, the silver scattering the scanner's light as a diffusion enlarger's
//wouldn't (the Callier effect). A slider for the rest.
const float colour_film_gamma = 0.6f;
const float bw_film_gamma = 0.9f;

float default_film_gamma(bool bw)
{
	return bw ? bw_film_gamma : colour_film_gamma;
}

//what the scan reads where the positive is mid grey, until the roll's own is measured
//(measure_grey in roll.hpp): neutral, no film or scanner assumed. A full scale grey printed
//far too bright, so it's 4 stops of the positive down from that at a colour film's gamma
const glm::vec3 default_grey(exp2f(-4.0f * colour_film_gamma));

//the film's gamma, the positive's exposure in stops, contrast doubles or halves the gamma at
//the ends, temp warms (red up, blue down), tint goes magenta (green down). Exposure and the
//gains reach the paper as print time and filtration
struct PrintSettings
{
	float film_gamma = colour_film_gamma;
	float exposure = 0.0f;
	float contrast = 0.0f;
	float temp = 0.0f;
	float tint = 0.0f;
	glm::vec3 grey = default_grey; //the roll's, measured, not a slider
};

//the scene linear positive, 0.18 at grey, adjusted. exposure comes first so contrast pivots
//on mid grey as exposed, and its stops are scaled by the contrast
glm::vec3 apply_settings(glm::vec3 linear, const PrintSettings& settings)
{
	linear = linear / 0.18f * exp2f(settings.exposure);
	linear = 0.18f * glm::pow(linear, glm::vec3(exp2f(settings.contrast)));
	//gains on the scene linear positive. temp moves red and blue half a stop each way per
	//unit, tint green half a stop
	return linear * glm::exp2(0.5f * glm::vec3(settings.temp, -settings.tint, -settings.temp));
}

//color is the scan, 0 to 1. Its transmittance relative to the roll's grey; the floor keeps a
//scan's black (the film holder, clipped noise) off infinity
glm::vec3 invert(glm::vec3 color, const PrintSettings& settings)
{
	glm::vec3 negative = glm::max(color, 1.0e-6f) / settings.grey;
	return apply_settings(negative_to_linear(negative, settings.film_gamma), settings);
}

//the same for display.fs
void set_invert(uint32_t program, const PrintSettings& settings)
{
	set_uniform(program, "film_gamma", settings.film_gamma);
	set_uniform(program, "exposure", settings.exposure);
	set_uniform(program, "contrast", settings.contrast);
	set_uniform(program, "temp", settings.temp);
	set_uniform(program, "tint", settings.tint);
	set_uniform(program, "grey", settings.grey);
}
