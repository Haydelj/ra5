#include "stdafx.hpp"

#include "lodepng.h"

#define TINY_DNG_WRITER_IMPLEMENTATION
#include "tiny_dng_writer.h"

namespace fs = std::filesystem;

#include "shader.hpp"
#include "color.hpp"

//Mid grey in log space, matches the shaders.
static const float log_grey = -1.71479842809f;

//paper density is log10, the curve works in natural log
static const float log10_to_ln = 2.30258509f;

//The paper curve from proccess.fs, kept in sync by hand.
static float paper_curve(float log_in, float dmax)
{
	float grey = atanhf(2.0f * log_grey / dmax + 1.0f);
	float log_out = log_in * 0.655f + grey;
	log_out = tanhf(log_out) * 0.5f - 0.5f;
	return log_out * dmax - log_grey;
}

//Samples the paper curve as a ProfileToneCurve, a flat list of (x, y) pairs.
//x is linear, with mid grey at 0.09 against our 0.18, so it is doubled on the way in.
static std::vector<float> paper_tone_curve(float dmax)
{
	const uint32_t point_count = 256;
	std::vector<float> curve;
	curve.reserve(point_count * 2);
	for(uint32_t i = 0; i < point_count; ++i)
	{
		//squared spacing, even spacing leaves the reader's spline to invent the toe
		float t = (float)i / (float)(point_count - 1);
		float x = t * t;

		//paper black, the curve asymptotes to this and never reaches 0
		float y = expf(-dmax);
		if(x > 0.0f)
		{
			float log_in = logf(x * 2.0f) - log_grey;
			y = expf(paper_curve(log_in, dmax) + log_grey);
		}
		curve.push_back(x);
		curve.push_back(glm::clamp(y, 0.0f, 1.0f));
	}
	return curve;
}

//The name carries D-max, so profiles at different settings stay distinct in Lightroom
//instead of collapsing onto one another.
static std::string paper_profile_name(float dmax)
{
	char buffer[32];
	snprintf(buffer, sizeof(buffer), "RA5 (D-max %.1f)", dmax);
	return buffer;
}

//One tag in the profile's IFD, with its value already in file order.
struct DcpEntry
{
	uint16_t tag;
	uint16_t type;
	uint32_t count;
	std::vector<uint8_t> data;
};

static void dcp_append(std::vector<uint8_t>& out, const void* src, size_t size)
{
	const uint8_t* bytes = (const uint8_t*)src;
	out.insert(out.end(), bytes, bytes + size);
}

static void dcp_add_string(std::vector<DcpEntry>& entries, uint16_t tag, const std::string& value)
{
	DcpEntry e = {tag, 2, (uint32_t)value.size() + 1, {}};
	dcp_append(e.data, value.c_str(), value.size() + 1);
	entries.push_back(e);
}

static void dcp_add_short(std::vector<DcpEntry>& entries, uint16_t tag, uint16_t value)
{
	DcpEntry e = {tag, 3, 1, {}};
	dcp_append(e.data, &value, sizeof(value));
	entries.push_back(e);
}

static void dcp_add_long(std::vector<DcpEntry>& entries, uint16_t tag, uint32_t value)
{
	DcpEntry e = {tag, 4, 1, {}};
	dcp_append(e.data, &value, sizeof(value));
	entries.push_back(e);
}

static void dcp_add_floats(std::vector<DcpEntry>& entries, uint16_t tag, const std::vector<float>& values)
{
	DcpEntry e = {tag, 11, (uint32_t)values.size(), {}};
	dcp_append(e.data, values.data(), values.size() * sizeof(float));
	entries.push_back(e);
}

static void dcp_add_srationals(std::vector<DcpEntry>& entries, uint16_t tag, const double* values, uint32_t count)
{
	DcpEntry e = {tag, 10, count, {}};
	for(uint32_t i = 0; i < count; ++i)
	{
		int32_t numerator = (int32_t)llround(values[i] * 10000.0);
		int32_t denominator = 10000;
		dcp_append(e.data, &numerator, sizeof(numerator));
		dcp_append(e.data, &denominator, sizeof(denominator));
	}
	entries.push_back(e);
}

//Writes a DNG camera profile holding the paper curve, so Lightroom can apply the paper
//rendering to the linear DNGs instead of its own default. A DCP is a TIFF with magic
//0x4352 and no image data, bound to our files through UniqueCameraModel.
static bool write_paper_dcp(const std::string& path, float dmax)
{
	std::vector<float> curve = paper_tone_curve(dmax * log10_to_ln);
	std::vector<DcpEntry> entries;

	//glm is column major, the tag wants row major
	double color_matrix[9];
	for(uint32_t r = 0; r < 3; ++r)
		for(uint32_t c = 0; c < 3; ++c)
			color_matrix[r * 3 + c] = xyz_to_rec2020[c][r];

	//CameraCalibrationSignature is omitted here and in the DNG, a profile only binds
	//to a file when the two signatures match
	dcp_add_string(entries, 50708, "RA5"); //UniqueCameraModel
	dcp_add_srationals(entries, 50721, color_matrix, 9); //ColorMatrix1
	dcp_add_short(entries, 50778, 21); //CalibrationIlluminant1, D65
	dcp_add_string(entries, 50936, paper_profile_name(dmax)); //ProfileName
	dcp_add_floats(entries, 50940, curve); //ProfileToneCurve
	dcp_add_long(entries, 50941, 0); //ProfileEmbedPolicy, allow copying

	std::sort(entries.begin(), entries.end(),
		[](const DcpEntry& a, const DcpEntry& b) { return a.tag < b.tag; });

	//header, then the IFD, then the values too big to sit inline
	const uint32_t header_size = 8;
	uint32_t ifd_size = 2 + (uint32_t)entries.size() * 12 + 4;
	uint32_t data_offset = header_size + ifd_size;

	std::vector<uint8_t> ifd;
	std::vector<uint8_t> data;
	uint16_t entry_count = (uint16_t)entries.size();
	dcp_append(ifd, &entry_count, sizeof(entry_count));

	for(uint32_t i = 0; i < entries.size(); ++i)
	{
		const DcpEntry& e = entries[i];
		dcp_append(ifd, &e.tag, sizeof(e.tag));
		dcp_append(ifd, &e.type, sizeof(e.type));
		dcp_append(ifd, &e.count, sizeof(e.count));

		if(e.data.size() <= 4)
		{
			uint8_t inline_value[4] = {0, 0, 0, 0};
			memcpy(inline_value, e.data.data(), e.data.size());
			dcp_append(ifd, inline_value, 4);
		}
		else
		{
			uint32_t offset = data_offset + (uint32_t)data.size();
			dcp_append(ifd, &offset, sizeof(offset));
			dcp_append(data, e.data.data(), e.data.size());
			if(data.size() & 1) data.push_back(0); //values start on even offsets
		}
	}
	uint32_t next_ifd = 0;
	dcp_append(ifd, &next_ifd, sizeof(next_ifd));

	std::ofstream file(path, std::ios::binary);
	if(!file)
	{
		std::cout << "ERROR::DCP::OPEN_FAILED\n" << path << std::endl;
		return false;
	}

	const uint16_t byte_order = 0x4949;
	const uint16_t magic = 0x4352; //not 42, this is what marks the file as a profile
	const uint32_t ifd_offset = header_size;
	file.write((const char*)&byte_order, sizeof(byte_order));
	file.write((const char*)&magic, sizeof(magic));
	file.write((const char*)&ifd_offset, sizeof(ifd_offset));
	file.write((const char*)ifd.data(), ifd.size());
	file.write((const char*)data.data(), data.size());
	return file.good();
}

//Writes the scene-linear positive as a 16-bit linear DNG. The data is darkened so the
//brightest pixel lands at 1.0 and BaselineExposure adds the stops back, leaving the full
//code range in use with nothing clipped.
static bool write_linear_dng(const std::string& path, const std::vector<glm::vec3>& positive,
    uint32_t width, uint32_t height, float dmax)
{
	float peak = 0.0f;
	for(uint32_t i = 0; i < positive.size(); ++i)
		peak = glm::max(peak, glm::max(positive[i].r, glm::max(positive[i].g, positive[i].b)));

	//the extra stop is the 0.18 -> 0.09 mid grey difference, and a negative value would
	//hit an unsigned cast in the writer
	double baseline_exposure = peak > 2.0f ? log2((double)peak) - 1.0 : 0.0;
	float scale = (float)pow(2.0, -(baseline_exposure + 1.0));

	std::vector<uint16_t> samples;
	samples.resize(positive.size() * 3);
	for(uint32_t i = 0; i < positive.size(); ++i)
	{
		glm::vec3 color = glm::clamp(positive[i] * scale, 0.0f, 1.0f) * 65535.0f + 0.5f;
		samples[i * 3 + 0] = (uint16_t)color.r;
		samples[i * 3 + 1] = (uint16_t)color.g;
		samples[i * 3 + 2] = (uint16_t)color.b;
	}

	tinydngwriter::DNGImage image;
	image.SetBigEndian(false);

	image.SetDNGVersion(1, 4, 0, 0);
	unsigned char backward_version[4] = {1, 1, 0, 0};
	image.SetTagByte(tinydngwriter::TIFFTAG_DNG_BACKWARD_VERSION, backward_version, 4);
	image.SetUniqueCameraModel("RA5"); //load bearing, the file will not load without it
	image.SetSoftware("RA5");

	image.SetSubfileType(false, false, false); //NewSubfileType = 0, full resolution image
	image.SetImageWidth(width);
	image.SetImageLength(height);
	image.SetRowsPerStrip(height);
	image.SetOrientation(1);

	//mandatory baseline TIFF tags, readers reject the file without them
	image.SetXResolution(1.0);
	image.SetYResolution(1.0);
	image.SetResolutionUnit(tinydngwriter::RESUNIT_NONE);
	image.SetPhotometric(tinydngwriter::PHOTOMETRIC_LINEARRAW);
	image.SetPlanarConfig(tinydngwriter::PLANARCONFIG_CONTIG);
	image.SetCompression(tinydngwriter::COMPRESSION_NONE);
	image.SetSamplesPerPixel(3);

	const unsigned short bits_per_sample[3] = {16, 16, 16};
	image.SetBitsPerSample(3, bits_per_sample);

	const unsigned short sample_format[3] = {tinydngwriter::SAMPLEFORMAT_UINT,
		tinydngwriter::SAMPLEFORMAT_UINT, tinydngwriter::SAMPLEFORMAT_UINT};
	image.SetSampleFormat(3, sample_format);

	const unsigned short black_level[3] = {0, 0, 0};
	image.SetBlackLevel(3, black_level);
	const double white_level[3] = {65535.0, 65535.0, 65535.0};
	image.SetWhiteLevelRational(3, white_level);

	//glm is column major, the tag wants row major
	double color_matrix[9];
	for(uint32_t r = 0; r < 3; ++r)
		for(uint32_t c = 0; c < 3; ++c)
			color_matrix[r * 3 + c] = xyz_to_rec2020[c][r];

	bool ok = image.SetColorMatrix1(3, color_matrix);
	image.SetCalibrationIlluminant1(21); //D65

	const double identity[9] = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
	ok = image.SetCameraCalibration1(3, identity) && ok;
	const double analog_balance[3] = {1.0, 1.0, 1.0};
	ok = image.SetAnalogBalance(3, analog_balance) && ok;

	//the balance is already baked in, a negative scan has no reference neutral to record
	const double as_shot_neutral[3] = {1.0, 1.0, 1.0};
	ok = image.SetAsShotNeutral(3, as_shot_neutral) && ok;
	ok = image.SetTagSrational(tinydngwriter::TIFFTAG_BASELINE_EXPOSURE, &baseline_exposure, 1) && ok;

	//embedded so the look travels with the file, a standalone dcp has to be installed
	//on every machine and will not sync between them
	//the two names bind to each other, they have to stay identical
	std::vector<float> curve = paper_tone_curve(dmax * log10_to_ln);
	std::string name = paper_profile_name(dmax);
	ok = image.SetTagString(tinydngwriter::TIFFTAG_PROFILE_NAME, name.c_str()) && ok;
	ok = image.SetTagString(tinydngwriter::TIFFTAG_AS_SHOT_PROFILE_NAME, name.c_str()) && ok;
	ok = image.SetTagFloat(tinydngwriter::TIFFTAG_PROFILE_TONE_CURVE,
		curve.data(), (unsigned int)curve.size()) && ok;

	image.SetImageData((const unsigned char*)samples.data(), samples.size() * sizeof(uint16_t));

	if(!ok)
	{
		std::cout << "ERROR::DNG::TAG_FAILED\n" << image.Error() << std::endl;
		return false;
	}

	tinydngwriter::DNGWriter writer(false);
	writer.AddImage(&image); //retains the pointer, image must outlive the write

	std::string err;
	if(!writer.WriteToFile(path.c_str(), &err))
	{
		std::cout << "ERROR::DNG::WRITE_FAILED\n" << err << std::endl;
		return false;
	}
	return true;
}

static void glfw_error_callback(int error, const char* description)
{
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

int main()
{
    glfwSetErrorCallback(glfw_error_callback);
    if(!glfwInit()) return 1;

    // GL 3.3 + GLSL 330
    const char* glsl_version = "#version 330 core";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "RA5", nullptr, nullptr);
    if(!window) return 1;
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // vsync

    GLenum err = glewInit();
    if(GLEW_OK != err)
    {
        /* Problem: glewInit failed, something is seriously wrong. */
        fprintf(stderr, "Error: %s\n", glewGetErrorString(err));
    }
    fprintf(stdout, "Status: Using GLEW %s\n", glewGetString(GLEW_VERSION));

    // Setup ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    // --- App state ---
    float exposure_slider = 0.0f;
    float film_exposure_slider = 0.0f;
    float contrast_slider = 0.0f;
    float temp_slider = 0.0f;
    float tint_slider = 0.0f;
    float saturation_slider = 0.0f;
    float dmax = 3.0f;
    bool advance_after_export = true;
    float film_gamma_slider = 0.6f;
    float rgamma_slider = 0.0f;
    float bgamma_slider = 0.0f;
    bool film_emu = false;
    bool tungsten_balance = false;

    std::vector<glm::vec3> negative;
    std::vector<glm::vec3> positive;
    std::vector<glm::vec3> paper;

    ShaderProgram image_inverter("./shaders/pass-through.vs", "./shaders/invert.fs");
    ShaderProgram image_proccesor("./shaders/pass-through.vs", "./shaders/proccess.fs");
    ShaderProgram display("./shaders/pass-through.vs", "./shaders/display.fs");
    ScreenFillingTri tri;

    std::string path = "./input";

    std::vector<std::string> paths;
    for(const auto& entry : fs::directory_iterator(path))
        paths.push_back(entry.path().string());

    bool monochrome = false;
    int32_t image_index = 0;
    while(!glfwWindowShouldClose(window))
    {
        std::string filepath = paths[image_index];
        std::string filename = filepath.substr(filepath.find_last_of("/\\") + 1);
        filename = filename.substr(0, filename.find_last_of("."));

        LibRaw raw;
        raw.imgdata.params.output_bps = 16;
        raw.imgdata.params.use_camera_wb = 0;
        raw.imgdata.params.use_auto_wb = 0;
        raw.imgdata.params.user_qual = 11;
        raw.imgdata.params.fbdd_noiserd = 0;
        raw.imgdata.params.no_auto_bright = 1;
        raw.imgdata.params.output_color = 5; //xyz
        raw.imgdata.params.gamm[0] = 1.0;
        raw.imgdata.params.gamm[1] = 0.0;

        float* d = raw.imgdata.color.pre_mul;  // daylight-balanced muls
        raw.imgdata.params.user_mul[0] = d[0];
        raw.imgdata.params.user_mul[1] = d[1];
        raw.imgdata.params.user_mul[2] = d[2];
        raw.imgdata.params.user_mul[3] = d[3];

        if (raw.open_file(filepath.c_str()) != LIBRAW_SUCCESS) {
            printf("Failed to open %s\n", filepath.c_str());
            continue;
        }
        if (raw.unpack() != LIBRAW_SUCCESS) {
            printf("Failed to unpack %s\n", filepath.c_str());
            continue;
        }

        raw.dcraw_process();

        int errcode;
        libraw_processed_image_t* image = raw.dcraw_make_mem_image(&errcode);

        float baseline_exposure = raw.imgdata.color.dng_levels.baseline_exposure;
        float scale = powf(2.0f, baseline_exposure);
        if(scale < 1.0f / 16.0f) scale = 1.0;
        scale *= 2.0; //correct grey point from 0.09 to 0.18

        int width  = image->width;
        int height = image->height;
        int channels = image->colors;
        uint16_t* data = (uint16_t*)image->data;

        negative.resize(width * height);
        positive.resize(width * height, glm::vec3(0.0f));
        paper.resize(width * height, glm::vec3(0.0f));

        //Monochrome
        if (channels == 1)
        {
            monochrome = true;
            for (uint32_t i = 0; i < (uint32_t)(width * height); ++i) {
                negative[i] = glm::max(glm::vec3(data[i]) / glm::vec3(65535.0f) * scale, 1.0e-6f);;
            }
        }
        else
        {
            monochrome = false;
            for (uint32_t i = 0; i < (uint32_t)(width * height); ++i) {
                glm::vec3 rgb(data[i * channels + 0], data[i * channels + 1], data[i * channels + 2]); // R, G, B (ignore img[i][3] = G2)
                negative[i] = glm::max(xyz_to_rec2020 * (rgb / glm::vec3(65535.0f) * scale), 1.0e-6f);
            }
        }

        LibRaw::dcraw_clear_mem(image);
        raw.recycle();

        Texture negative_texture(width, height, negative.data());
        Texture positive_texture(width, height, positive.data());
        Texture paper_texture(width, height, paper.data());

        FrameBuffer posstive_buffer, paper_buffer;
        attach(posstive_buffer, positive_texture);
        attach(paper_buffer, paper_texture);

        // Main loop
        while(!glfwWindowShouldClose(window))
        {
            glfwPollEvents();

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            // ---- Your UI goes here ----
            int32_t temp = image_index;
            ImGui::Begin("Image Controls");
            ImGui::Text("%s", filename.c_str());
            ImGui::InputInt("Image", &image_index);
            ImGui::Checkbox("Film Emulation", &film_emu);
            if(film_emu)
            {
                ImGui::SeparatorText("Film Settings");
                ImGui::Checkbox("Tungsten Balance", &tungsten_balance);
                ImGui::SliderFloat("Film Exposure", &film_exposure_slider, -3.0f, 3.0f);
            }

            ImGui::SeparatorText("Corrections");
            if(ImGui::Button("Default"))
            {
                film_gamma_slider = 0.6f;
                rgamma_slider = 0.0f;
                bgamma_slider = 0.0f;
            }
            ImGui::SameLine();
            if(ImGui::Button("Vision3 C41"))
            {
                film_gamma_slider = 0.6f;
                rgamma_slider = 0.2f;
                bgamma_slider = 0.1f;
            }
            if(ImGui::Button("Vision3 ECN"))
            {
                film_gamma_slider = 0.5f;
                rgamma_slider = 0.2f;
                bgamma_slider = 0.1f;
            }
            ImGui::SliderFloat("Film Gamma", &film_gamma_slider, 0.3f, 1.2f);
            ImGui::SliderFloat("Red Gamma", &rgamma_slider, -1.0, 1.0);
            ImGui::SliderFloat("Blue Gamma", &bgamma_slider, -1.0, 1.0);

            ImGui::SeparatorText("Inverter Settings");
            if(ImGui::Button("Reset##inverter"))
            {
                exposure_slider = 0.0;
                temp_slider = 0.0;
                tint_slider = 0.0;
            }
            ImGui::SliderFloat("Exposure", &exposure_slider, -2.0f, 2.0f);
            if(!monochrome)
            {
                ImGui::SliderFloat("Temp", &temp_slider, -1.0, 1.0f);
                ImGui::SliderFloat("Tint", &tint_slider, -1.0f, 1.0f);
            }

            ImGui::SeparatorText("Paper Settings");
            if(ImGui::Button("Reset##paper"))
            {
                contrast_slider = 0.0;
                dmax = 3.0f;
                saturation_slider = 0.0;
            }
            ImGui::SliderFloat("Contrast", &contrast_slider, -1.0, 1.0f);
            ImGui::SliderFloat("D-max", &dmax, 1.7f, 4.3f, "%.1f");
            //the format only rounds what is drawn, the value has to be snapped too or
            //two profiles that print the same name can carry different curves
            dmax = roundf(dmax * 10.0f) * 0.1f;
            if(!monochrome)
            {
                ImGui::SliderFloat("Saturation", &saturation_slider, -1.0f, 1.0f);
            }
            ImGui::SeparatorText("Export");
            //deferred, the render passes below have not run yet this frame
            bool export_png = ImGui::Button("PNG");
            ImGui::SameLine();
            bool export_dng = ImGui::Button("DNG");
            ImGui::SameLine();
            bool export_profile = ImGui::Button("Profile");
            ImGui::Checkbox("Advance After Export", &advance_after_export);

            ImGui::End();

            float film_exposure = powf(2.0, film_exposure_slider);
            float exposure = powf(2.0, exposure_slider);
            float contrast = powf(2.0, contrast_slider);
            float film_gamma = film_gamma_slider;
            float saturation = saturation_slider + 1.0f;

            glm::vec3 cmy = glm::vec3(powf(2.0, temp_slider * -0.39f), powf(2.0, tint_slider * 0.5f), powf(2.0, temp_slider * 0.85f));

            if(!film_emu)
            {
                cmy *= glm::vec3(0.6f, 1.0, 1.8f);
            }

            if(monochrome)
            {
                cmy = glm::vec3(1.0f);
            }

            glm::vec3 gamma_comp = glm::vec3(powf(2.0f, rgamma_slider), 1.0, powf(2.0f, bgamma_slider));
            cmy /= glm::dot(cmy, glm::vec3(0.2627, 0.6780, 0.0593));

            // Render
            ImGui::Render();

            int display_w, display_h;
            glfwGetFramebufferSize(window, &display_w, &display_h);

            glUseProgram(image_inverter.shader_program);
            glBindFramebuffer(GL_FRAMEBUFFER, posstive_buffer.fbo);
            glViewport(0, 0, negative_texture.width, negative_texture.height);
            set_uniform(image_inverter, "res", glm::vec2(negative_texture.width, negative_texture.height));
            set_uniform(image_inverter, "use_film_emu", (int32_t)film_emu);
            set_uniform(image_inverter, "tungsten_balance", (int32_t)tungsten_balance);
            set_uniform(image_inverter, "film_exposure", film_exposure);
            set_uniform(image_inverter, "film_gamma", film_gamma);
            set_uniform(image_inverter, "cmy", cmy);
            set_uniform(image_inverter, "exposure", exposure);
            set_uniform(image_inverter, "gamma_comp", gamma_comp);
            glBindTexture(GL_TEXTURE_2D, negative_texture.texture);
            draw(tri);

            glUseProgram(image_proccesor.shader_program);
            glBindFramebuffer(GL_FRAMEBUFFER, paper_buffer.fbo);
            glViewport(0, 0, positive_texture.width, positive_texture.height);
            set_uniform(image_proccesor, "res", glm::vec2(positive_texture.width, positive_texture.height));
            set_uniform(image_proccesor, "saturation", saturation);
            set_uniform(image_proccesor, "contrast", contrast);
            set_uniform(image_proccesor, "dmax", dmax * log10_to_ln);
            glBindTexture(GL_TEXTURE_2D, positive_texture.texture);
            draw(tri);

            glUseProgram(display.shader_program);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, display_w, display_h);
            set_uniform(display, "res", glm::vec2(display_w, display_h));
            set_uniform(display, "tex_res", glm::vec2(paper_texture.width, paper_texture.height));
            glBindTexture(GL_TEXTURE_2D, paper_texture.texture);
            glGenerateMipmap(GL_TEXTURE_2D);
            draw(tri);

            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            if(export_profile)
            {
                //contrast stays a develop control, the profile is just the paper curve
                write_paper_dcp("output/" + paper_profile_name(dmax) + ".dcp", dmax);
            }

            if(export_png)
            {
                copy(paper.data(), paper_texture);

                std::vector<uint8_t> png_data;
                png_data.resize(paper.size() * 3);
                for(uint32_t i = 0; i < paper.size(); ++i)
                {
                    glm::vec3 color = glm::clamp(paper[i], 0.0f, 1.0f) * 255.0f + 0.5f;
                    png_data[i * 3 + 0] = (uint8_t)color.r;
                    png_data[i * 3 + 1] = (uint8_t)color.g;
                    png_data[i * 3 + 2] = (uint8_t)color.b;
                }
                lodepng::encode(("output/" + filename + ".png").c_str(), png_data.data(), paper_texture.width, paper_texture.height, LCT_RGB, 8);
            }

            if(export_dng)
            {
                //scene linear, the paper curve lives in the profile instead
                copy(positive.data(), positive_texture);
                write_linear_dng("output/" + filename + ".dng", positive,
                    positive_texture.width, positive_texture.height, dmax);
            }

            if(advance_after_export && (export_png || export_dng))
            {
                image_index++;
            }

            glfwSwapBuffers(window);

            image_index = fmin(fmax(image_index, 0), paths.size() - 1);
            if(temp != image_index)
                break;
        }
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}