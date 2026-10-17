#pragma once
#include "stdafx.hpp"

// Rec.2020 → XYZ (D65)
const static glm::mat3 xyz_to_rec2020 = glm::transpose(glm::mat3(
	1.71666343f, -0.35567332f, -0.25336809f,
	-0.66667384f, 1.61645574f, 0.01576830f,
	0.01764248f, -0.04973099f, 0.94224328f
));

//The white Lightroom reports as As Shot, 5500K +10 tint in Adobe's temperature/tint model
//(dng_temperature::Get_xy_coord, Robertson table, tint scale -3000). Round trips to
//5500K +10.0 through Adobe's inverse.
const static glm::dvec2 profile_white_xy = glm::dvec2(0.332456, 0.347454);

//ColorMatrix1 for the DNG and DCP, row major as the tags want it. Lightroom reads the
//As Shot white off whatever xy camera (1,1,1) maps to, which for plain xyz_to_rec2020 is
//D65 (~6500K). So the matrix first Bradford adapts profile_white_xy onto D65: camera
//white now reads as profile_white_xy, and when Lightroom adapts that white to D50 with
//the same linear Bradford the two adaptations cancel. The render is unchanged, only the
//temp/tint readout moves.
//The camera's channels are the print's layers, layers_to_rec2020 the colour each stands
//for (dye_primaries in stock_lut.hpp). Its columns sum to white, so camera (1,1,1) is
//still D65 and the adaptation above holds.
static void profile_color_matrix(double out[9], const glm::mat3& layers_to_rec2020)
{
	const glm::dmat3 bradford = glm::transpose(glm::dmat3(
		0.8951, 0.2664, -0.1614,
		-0.7502, 1.7135, 0.0367,
		0.0389, -0.0685, 1.0296
	));

	//the white the matrix actually maps to (1,1,1), rather than a nominal D65
	glm::dmat3 to_camera = glm::inverse(glm::dmat3(layers_to_rec2020)) * glm::dmat3(xyz_to_rec2020);
	glm::dvec3 d65 = glm::inverse(to_camera) * glm::dvec3(1.0);
	d65 /= d65.y;

	const glm::dvec2& w = profile_white_xy;
	glm::dvec3 white = glm::dvec3(w.x / w.y, 1.0, (1.0 - w.x - w.y) / w.y);

	glm::dvec3 gain = (bradford * d65) / (bradford * white);
	glm::dmat3 adapt = glm::inverse(bradford) * glm::dmat3(
		gain.x, 0.0, 0.0,
		0.0, gain.y, 0.0,
		0.0, 0.0, gain.z) * bradford;

	//glm is column major, the tag wants row major
	glm::dmat3 m = to_camera * adapt;
	for(uint32_t r = 0; r < 3; ++r)
		for(uint32_t c = 0; c < 3; ++c)
			out[r * 3 + c] = m[c][r];
}
