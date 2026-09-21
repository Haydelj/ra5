#pragma once
#include "stdafx.hpp"

// Rec.2020 → XYZ (D65)
const static glm::mat3 xyz_to_rec2020 = glm::transpose(glm::mat3(
	1.71666343f, -0.35567332f, -0.25336809f,
	-0.66667384f, 1.61645574f, 0.01576830f,
	0.01764248f, -0.04973099f, 0.94224328f
));
