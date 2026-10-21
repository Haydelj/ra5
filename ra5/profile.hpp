#pragma once
#include "stdafx.hpp"
#include "inverter.hpp"

//The camera profile that carries a paper into Lightroom. Built once into a list of tags, so
//the DCP and the DNG's embedded copy are written from the same values: Lightroom tells
//profiles apart by name and by a hash of their contents, and two that share a name but differ
//in a single float show up twice.

//Lightroom runs BaselineExposure through its exposure operator rather than a multiply:
//white is held and the gain is given back through a shoulder, so a file tagged +3 renders
//its highlights well below 8x. Our tone curve is applied after that and has to undo it.
//Measured off a 256 patch chart carrying an identity tone curve at BaselineExposure 3,
//as the render against the post baseline value, log spaced in x over [0.004, 8.0].
//
//Gain upstream of the operator composes into it as a plain multiply, the Exposure slider
//included: charts at -1, 0 and +1 match the table read at x/2 and 2x to 0.044 stops. So
//one inverse covers every Exposure setting, and the slider moves the paper along its
//print exposure axis the way enlarger time does.
const float lr_shoulder_x0 = 0.004f;
const float lr_shoulder_x1 = 8.0f;
const float lr_shoulder[] = {
	0.003109f, 0.003238f, 0.003358f, 0.003460f, 0.003594f, 0.003674f, 0.003799f, 0.003931f,
	0.004068f, 0.004210f, 0.004345f, 0.004498f, 0.004652f, 0.004816f, 0.004978f, 0.005142f,
	0.005316f, 0.005502f, 0.005686f, 0.005883f, 0.006078f, 0.006285f, 0.006492f, 0.006710f,
	0.006937f, 0.007164f, 0.007412f, 0.007661f, 0.007921f, 0.008181f, 0.008451f, 0.008733f,
	0.009025f, 0.009329f, 0.009644f, 0.009960f, 0.010288f, 0.010623f, 0.010972f, 0.011335f,
	0.011711f, 0.012098f, 0.012489f, 0.012891f, 0.013304f, 0.013729f, 0.014174f, 0.014632f,
	0.015100f, 0.015589f, 0.016081f, 0.016597f, 0.017123f, 0.017678f, 0.018244f, 0.018832f,
	0.019442f, 0.020063f, 0.020708f, 0.021372f, 0.022049f, 0.022754f, 0.023480f, 0.024232f,
	0.024997f, 0.025794f, 0.026613f, 0.027454f, 0.028327f, 0.029225f, 0.030149f, 0.031118f,
	0.032094f, 0.033111f, 0.034151f, 0.035233f, 0.036340f, 0.037489f, 0.038673f, 0.039887f,
	0.041148f, 0.042436f, 0.043754f, 0.045124f, 0.046530f, 0.047987f, 0.049487f, 0.051043f,
	0.052632f, 0.054275f, 0.055965f, 0.057708f, 0.059508f, 0.061364f, 0.063289f, 0.065266f,
	0.067302f, 0.069394f, 0.071550f, 0.073774f, 0.076063f, 0.078428f, 0.080861f, 0.083372f,
	0.085960f, 0.088624f, 0.091367f, 0.094199f, 0.097119f, 0.100129f, 0.103238f, 0.106442f,
	0.109744f, 0.113147f, 0.116649f, 0.120262f, 0.123974f, 0.127808f, 0.131754f, 0.135822f,
	0.140006f, 0.144318f, 0.148775f, 0.153348f, 0.158064f, 0.162938f, 0.167961f, 0.173136f,
	0.178455f, 0.183953f, 0.189617f, 0.195452f, 0.201444f, 0.207600f, 0.213947f, 0.220464f,
	0.227141f, 0.233979f, 0.240994f, 0.248180f, 0.255526f, 0.263036f, 0.270715f, 0.278564f,
	0.286582f, 0.294758f, 0.303105f, 0.311631f, 0.320324f, 0.329196f, 0.338243f, 0.347457f,
	0.356843f, 0.366400f, 0.376120f, 0.386000f, 0.396031f, 0.406199f, 0.416487f, 0.426888f,
	0.437379f, 0.447962f, 0.458615f, 0.469312f, 0.480054f, 0.490834f, 0.501629f, 0.512440f,
	0.523266f, 0.534094f, 0.544912f, 0.555728f, 0.566514f, 0.577273f, 0.588006f, 0.598700f,
	0.609339f, 0.619922f, 0.630447f, 0.640902f, 0.651278f, 0.661571f, 0.671772f, 0.681879f,
	0.691880f, 0.701766f, 0.711532f, 0.721178f, 0.730694f, 0.740072f, 0.749311f, 0.758404f,
	0.767345f, 0.776125f, 0.784746f, 0.793200f, 0.801485f, 0.809591f, 0.817520f, 0.825267f,
	0.832829f, 0.840204f, 0.847389f, 0.854383f, 0.861184f, 0.867790f, 0.874200f, 0.880414f,
	0.886433f, 0.892255f, 0.897881f, 0.903314f, 0.908552f, 0.913597f, 0.918449f, 0.923115f,
	0.927596f, 0.931893f, 0.936006f, 0.939942f, 0.943701f, 0.947290f, 0.950710f, 0.953969f,
	0.957066f, 0.960010f, 0.962801f, 0.965444f, 0.967945f, 0.970311f, 0.972544f, 0.974651f,
	0.976633f, 0.978498f, 0.980249f, 0.981894f, 0.983435f, 0.984877f, 0.986228f, 0.987492f,
	0.988672f, 0.989773f, 0.990804f, 0.991769f, 0.992671f, 0.993515f, 0.994308f, 0.995056f,
	0.995784f, 0.996470f, 0.997115f, 0.997708f, 0.998262f, 0.998770f, 0.999343f, 1.000000f
};

//Inverts the shoulder. u is what Lightroom hands the tone curve, the return is the post
//baseline value that produced it. The table is log spaced in x and close to a power law
//in the toe, so the whole thing interpolates in log-log.
float lr_shoulder_inv(float u)
{
	const int count = (int)(sizeof(lr_shoulder) / sizeof(lr_shoulder[0]));
	const float log_x0 = logf(lr_shoulder_x0);
	const float step = (logf(lr_shoulder_x1) - log_x0) / (float)(count - 1);

	if(u <= 0.0f) return 0.0f;
	if(u >= lr_shoulder[count - 1]) return lr_shoulder_x1;

	//below the measured range the toe is a straight line in log-log, so run the first
	//segment's slope back out rather than clamping and flattening the black end
	if(u < lr_shoulder[0])
	{
		float slope = step / (logf(lr_shoulder[1]) - logf(lr_shoulder[0]));
		return expf(log_x0 + (logf(u) - logf(lr_shoulder[0])) * slope);
	}

	int lo = 0, hi = count - 1;
	while(hi - lo > 1)
	{
		int mid = (lo + hi) / 2;
		if(lr_shoulder[mid] <= u) lo = mid; else hi = mid;
	}
	float t = (logf(u) - logf(lr_shoulder[lo])) /
		(logf(lr_shoulder[hi]) - logf(lr_shoulder[lo]));
	return expf(log_x0 + ((float)lo + t) * step);
}


//The DNG's channels declared as Lightroom's working space, linear ProPhoto (ROMM), so its
//camera to working space step is the identity and nothing clips before the profile: the
//positive is Status M, not colorimetric, so any matrix would only be a declaration anyway.
//ProPhoto to XYZ, both D50; the rows sum to D50's white.
const double prophoto_to_xyz[9] =
{
	0.7976749, 0.1351917, 0.0313534,
	0.2880402, 0.7118741, 0.0000857,
	0.0000000, 0.0000000, 0.8252100,
};
const double xyz_to_prophoto[9] =
{
	 1.3459433, -0.2556075, -0.0511118,
	-0.5445989,  1.5081673,  0.0205351,
	 0.0000000,  0.0000000,  1.2118128,
};

//The paper's name as the picker shows it. RA5's own off their defaults carry their settings
//too, so different curves never share a name. The DCP's file name too, so no slashes.
std::string profile_name(const Paper& paper, const RA5Settings& ra5, const Inverter& model)
{
	char buffer[128];
	snprintf(buffer, sizeof(buffer), "%s", paper.name);
	if(model.view_gain != 1.0f && ra5.view_rolloff != default_view_rolloff)
		snprintf(buffer, sizeof(buffer), "%s (roll-off %.2f)", paper.name, ra5.view_rolloff);
	if(paper.source == Source::ra5_sub && (ra5.sub.dmax != RA5SubSettings().dmax || ra5.sub.saturation != RA5SubSettings().saturation))
		snprintf(buffer, sizeof(buffer), "%s (D-max %.2f, saturation %+.2f)", paper.name, ra5.sub.dmax, ra5.sub.saturation);
	if(paper.source == Source::ra5_add && !(ra5.add == RA5AddSettings()))
		snprintf(buffer, sizeof(buffer), "%s (D-max %.2f, saturation %.2f)", paper.name, ra5.add.dmax, ra5.add.saturation);
	if(paper.source == Source::ra5_mono && !(ra5.mono == RA5MonoSettings()))
		snprintf(buffer, sizeof(buffer), "%s (D-max %.2f)", paper.name, ra5.mono.dmax);
	std::string name = buffer;
	std::string grade = paper_grade(ra5, paper.folder);
	if(!grade.empty()) name += " (" + grade + ")";
	if(paper.source == Source::ra5_sub && ra5.sub.cool_shadows) name += " (cool shadows)";
	if(model.filter >= 0 && ra5.filter != mono_pan) name += std::string(" (") + mono_filters[ra5.filter].name + ")";
	return name;
}

//The paper's grey scale as a ProfileToneCurve, a flat list of (x, y) pairs. The curve sees
//Lightroom's render, so each x is carried back through the shoulder to the positive: the
//DNG stores it at 1/16 and +3 brings it to half, Lightroom's mid grey being 0.09 against our
//0.18. y is the print's luminance off print_stops, clamped to the lookup's range as the
//preview is.
std::vector<float> tone_curve(const Inverter& paper)
{
	const int32_t point_count = 256;
	const glm::vec3& luma = rec2020_luma;
	std::vector<float> samples;
	for(int32_t i = 0; i < point_count; ++i)
	{
		//squared spacing, even spacing leaves the reader's spline to invent the toe
		float t = (float)i / (float)(point_count - 1);
		float x = t * t;
		float stops = lut_lo;
		if(x > 0.0f) stops = glm::clamp(log2f(lr_shoulder_inv(x) * 2.0f / 0.18f), lut_lo, lut_hi);
		samples.push_back(x);
		samples.push_back(glm::clamp(glm::dot(print_stops(paper, glm::vec3(stops)), luma), 0.0f, 1.0f));
	}
	return samples;
}

//Hue in [0, 6), as the DNG SDK has it.
glm::vec3 rgb_to_hsv(glm::vec3 rgb)
{
	float v = std::max(rgb.r, std::max(rgb.g, rgb.b));
	float gap = v - std::min(rgb.r, std::min(rgb.g, rgb.b));
	if(gap <= 0.0f) return glm::vec3(0.0f, 0.0f, v);
	float h;
	if(rgb.r == v)
	{
		h = (rgb.g - rgb.b) / gap;
		if(h < 0.0f) h += 6.0f;
	}
	else if(rgb.g == v) h = 2.0f + (rgb.b - rgb.r) / gap;
	else h = 4.0f + (rgb.r - rgb.g) / gap;
	return glm::vec3(h, gap / v, v);
}

glm::vec3 hsv_to_rgb(glm::vec3 hsv)
{
	float h = hsv.x, s = hsv.y, v = hsv.z;
	int32_t i = (int32_t)h;
	float f = h - (float)i;
	float p = v * (1.0f - s), q = v * (1.0f - s * f), t = v * (1.0f - s * (1.0f - f));
	switch(i % 6)
	{
		case 0: return glm::vec3(v, t, p);
		case 1: return glm::vec3(q, v, p);
		case 2: return glm::vec3(p, v, t);
		case 3: return glm::vec3(p, q, v);
		case 4: return glm::vec3(t, p, v);
		default: return glm::vec3(v, p, q);
	}
}

//Lightroom applies a ProfileToneCurve hue preserving: the largest and smallest channels go
//through the curve, the middle one keeps its place between them. This undoes that, taking
//the colour Lightroom should show to the one it has to be handed.
glm::vec3 inverse_rgb_tone(const std::vector<float>& curve, glm::vec3 out)
{
	auto inverse = [&curve](float y)
	{
		size_t count = curve.size() / 2;
		if(y <= curve[1]) return curve[0];
		if(y >= curve[count * 2 - 1]) return curve[count * 2 - 2];
		size_t lo = 0, hi = count - 1;
		while(hi - lo > 1)
		{
			size_t mid = (lo + hi) / 2;
			if(curve[mid * 2 + 1] <= y) lo = mid; else hi = mid;
		}
		float t = (y - curve[lo * 2 + 1]) / (curve[hi * 2 + 1] - curve[lo * 2 + 1]);
		return curve[lo * 2] + t * (curve[hi * 2] - curve[lo * 2]);
	};

	int32_t order[3] = {0, 1, 2};
	std::sort(order, order + 3, [&out](int32_t a, int32_t b) { return out[a] < out[b]; });
	float lo = out[order[0]], mid = out[order[1]], hi = out[order[2]];

	glm::vec3 in;
	in[order[0]] = inverse(lo);
	in[order[2]] = inverse(hi);
	float t = hi > lo ? (mid - lo) / (hi - lo) : 0.0f;
	in[order[1]] = in[order[0]] + t * (in[order[2]] - in[order[0]]);
	return in;
}

//The print's colour, linear Rec.2020 under D65, to Lightroom's linear ProPhoto, Bradford
//adapted to D50. Paper white stays (1, 1, 1).
glm::mat3 rec2020_to_prophoto()
{
	const glm::mat3 bradford_d65_to_d50 = glm::transpose(glm::mat3(
		1.0478112f, 0.0228866f, -0.0501270f,
		0.0295424f, 0.9904844f, -0.0170491f,
		-0.0092345f, 0.0150436f, 0.7521316f));
	glm::mat3 to_prophoto = glm::transpose(glm::mat3(
		(float)xyz_to_prophoto[0], (float)xyz_to_prophoto[1], (float)xyz_to_prophoto[2],
		(float)xyz_to_prophoto[3], (float)xyz_to_prophoto[4], (float)xyz_to_prophoto[5],
		(float)xyz_to_prophoto[6], (float)xyz_to_prophoto[7], (float)xyz_to_prophoto[8]));
	return to_prophoto * bradford_d65_to_d50 * glm::inverse(xyz_to_rec2020);
}

//The LookTable's nodes: hue, saturation, and value, sRGB encoded so they crowd into the
//shadows.
const int32_t look_hues = 72;
const int32_t look_sats = 24;
const int32_t look_vals = 24;

//The LookTable that carries the paper's colour into Lightroom: per node a hue shift in
//degrees, a saturation scale and a value scale, value slowest and saturation fastest.
//Lightroom applies it in linear ProPhoto after its exposure shoulder, before the tone curve.
//Each node is a colour as Lightroom holds it there: back through the shoulder to the
//positive (the DNG's channels, declared ProPhoto), printed as the preview does, and moved to
//whatever the tone curve turns into that print. A grey can't take a tint, a LookTable has no
//hue at zero saturation, so a stock's toe tint stays in the preview.
std::vector<float> look_table(const Inverter& paper, const std::vector<float>& curve)
{
	std::vector<float> data(look_hues * look_sats * look_vals * 3);
	glm::mat3 to_prophoto = rec2020_to_prophoto();
	float black = curve[1];
	auto encode = [](float v) { return v <= 0.0031308f ? v * 12.92f : 1.055f * powf(v, 1.0f / 2.4f) - 0.055f; };

	for(int32_t v = 0; v < look_vals; ++v)
		for(int32_t h = 0; h < look_hues; ++h)
			for(int32_t s = 0; s < look_sats; ++s)
			{
				float* node = &data[((v * look_hues + h) * look_sats + s) * 3];
				//black has no colour to move, so the bottom row takes the one above's
				float encoded = (float)std::max(v, 1) / (float)(look_vals - 1);
				float value = encoded <= 0.04045f ? encoded / 12.92f : powf((encoded + 0.055f) / 1.055f, 2.4f);
				glm::vec3 hsv(6.0f * (float)h / (float)look_hues, (float)s / (float)(look_sats - 1), value);
				glm::vec3 rgb = hsv_to_rgb(hsv);

				//the positive is twice the post baseline value, as in tone_curve
				glm::vec3 positive(lr_shoulder_inv(rgb.r), lr_shoulder_inv(rgb.g), lr_shoulder_inv(rgb.b));
				positive *= 2.0f;
				glm::vec3 stops = glm::clamp(glm::log2(glm::max(positive, 1e-30f) / 0.18f), lut_lo, lut_hi);
				glm::vec3 target = glm::clamp(to_prophoto * print_stops(paper, stops), black, 1.0f);
				glm::vec3 got = rgb_to_hsv(inverse_rgb_tone(curve, target));

				float shift = (got.x - hsv.x) * 60.0f;
				if(shift > 180.0f) shift -= 360.0f;
				if(shift < -180.0f) shift += 360.0f;
				node[0] = s > 0 ? shift : 0.0f;
				node[1] = s > 0 ? got.y / hsv.y : 1.0f;
				//an sRGB encoded table scales the encoded value, measured off Lightroom
				node[2] = encode(got.z) / encoded;
			}

	//a grey has no hue to shift or saturation to scale, so the first column takes the next
	//one's, and interpolation toward grey doesn't pull a near grey's hue or saturation halfway
	//back
	for(int32_t v = 0; v < look_vals; ++v)
		for(int32_t h = 0; h < look_hues; ++h)
		{
			float* node = &data[((v * look_hues + h) * look_sats) * 3];
			node[0] = node[3];
			node[1] = node[4];
		}
	return data;
}

//One tag of a profile, as the TIFF type it is written with: 2 ascii (text), 3 short, 4 long,
//10 srational, 11 float (values).
struct ProfileTag
{
	uint16_t tag;
	uint16_t type;
	std::string text;
	std::vector<double> values;
};

//Everything the profile is, in one place. CameraCalibrationSignature is left out here and in
//the DNG: a profile only binds to a file when the two match.
//UniqueCameraModel, what binds the profiles to our DNGs, which carry it from their embedded
//profile. Every paper prints any negative, so it's one for all, and versioned: Lightroom tells
//profiles apart by name and contents, so when the model changes what a name prints, this moves
//on, and old DNGs keep the profiles they were made with while new ones see only the new
const char* camera_model = "RA5.01";

std::vector<ProfileTag> build_profile(const Paper& paper, const RA5Settings& ra5, const Inverter& model)
{
	std::vector<float> curve = tone_curve(model);
	std::vector<float> look = look_table(model, curve);
	return {
		{50708, 2, camera_model, {}}, //UniqueCameraModel
		{50721, 10, "", std::vector<double>(xyz_to_prophoto, xyz_to_prophoto + 9)}, //ColorMatrix1
		{50778, 3, "", {23}}, //CalibrationIlluminant1, D50 so nothing is adapted
		{50936, 2, profile_name(paper, ra5, model), {}}, //ProfileName
		{50940, 11, "", std::vector<double>(curve.begin(), curve.end())}, //ProfileToneCurve
		{50941, 4, "", {0}}, //ProfileEmbedPolicy, allow copying
		{50964, 10, "", std::vector<double>(prophoto_to_xyz, prophoto_to_xyz + 9)}, //ForwardMatrix1
		{50981, 4, "", {look_hues, look_sats, look_vals}}, //ProfileLookTableDims
		{50982, 11, "", std::vector<double>(look.begin(), look.end())}, //ProfileLookTableData
		{51108, 4, "", {1}}, //ProfileLookTableEncoding, sRGB
	};
}

const ProfileTag* find_tag(const std::vector<ProfileTag>& profile, uint16_t tag)
{
	for(const ProfileTag& t : profile)
		if(t.tag == tag) return &t;
	return nullptr;
}
