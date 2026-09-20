#include "stdafx.hpp"

const static glm::mat3 rec709_to_xyz = glm::transpose(glm::mat3(
	0.412453f, 0.357580f, 0.180423f,  // row 0
	0.212671f, 0.715160f, 0.072169f,  // row 1
	0.019334f, 0.119193f, 0.950227f   // row 2
));

const static glm::mat3 xyz_to_rec709 = glm::transpose(glm::mat3(
	3.2406f, -1.5372f, -0.4986f,
	-0.9689f, 1.8758f, 0.0415f,
	0.0557f, -0.2040f, 1.0570f
));

// Rec.2020 → XYZ (D65)
const static glm::mat3 rec2020_to_xyz = glm::transpose(glm::mat3(
	0.63695351f, 0.14461919f, 0.16885585f,
	0.26269834f, 0.67800877f, 0.05929290f,
	0.00000000f, 0.02807314f, 1.06082723f
));

const static glm::mat3 xyz_to_rec2020 = glm::transpose(glm::mat3(
	1.71666343f, -0.35567332f, -0.25336809f,
	-0.66667384f, 1.61645574f, 0.01576830f,
	0.01764248f, -0.04973099f, 0.94224328f
));
