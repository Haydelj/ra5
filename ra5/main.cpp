#include "stdafx.hpp"

#include "lodepng.h"

namespace fs = std::filesystem;

#include "shader.hpp"
#include "color.hpp"
#include "dng.hpp"
#include "stock_lut.hpp"

static void glfw_error_callback(int error, const char* description)
{
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

//The paper's characteristic curves: print density against scene exposure in stops, mid
//grey where the lines cross. Shadows are on the left, where a stock's toe and its layers'
//crossover show. lut is null for the tanh, drawn as its one curve at dmax.
static void plot_paper_curves(const StockLut* lut, float dmax)
{
    const float stops_lo = -8.0f;
    const float stops_hi = 8.0f;
    const float grey_density = -log10f(0.18f);

    //the densest layer's D-max, the curves' shadow ends
    float top = dmax;
    if(lut) top = std::max(lut->densities.front().x, std::max(lut->densities.front().y, lut->densities.front().z));

    ImVec2 size(ImGui::GetContentRegionAvail().x, 140.0f);
    ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::Dummy(size);
    auto to_screen = [&](float stops, float density)
    {
        return ImVec2(origin.x + (stops - stops_lo) / (stops_hi - stops_lo) * size.x,
                      origin.y + (1.0f - density / top) * size.y);
    };

    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), IM_COL32(24, 24, 24, 255));
    for(float stops = stops_lo + 2.0f; stops < stops_hi; stops += 2.0f)
        draw->AddLine(to_screen(stops, 0.0f), to_screen(stops, top), IM_COL32(48, 48, 48, 255));
    draw->AddLine(to_screen(0.0f, 0.0f), to_screen(0.0f, top), IM_COL32(96, 96, 96, 255));
    draw->AddLine(to_screen(stops_lo, grey_density), to_screen(stops_hi, grey_density), IM_COL32(96, 96, 96, 255));

    const int32_t point_count = 128;
    ImVec2 points[3][point_count];
    for(int32_t i = 0; i < point_count; ++i)
    {
        float stops = stops_lo + (stops_hi - stops_lo) * (float)i / (float)(point_count - 1);
        float log_in = stops * logf(2.0f);
        glm::vec3 density;
        if(lut) density = sample_curves(lut->densities, log_in);
        else density = glm::vec3(-(paper_curve(log_in, dmax * log10_to_ln) + log_grey) / log10_to_ln);
        for(int32_t c = 0; c < 3; ++c)
            points[c][i] = to_screen(stops, density[c]);
    }

    if(!lut)
    {
        draw->AddPolyline(points[1], point_count, IM_COL32(220, 220, 220, 255), 0, 1.5f);
        return;
    }
    //green last, it carries the tone
    draw->AddPolyline(points[2], point_count, IM_COL32(90, 130, 255, 255), 0, 1.5f);
    draw->AddPolyline(points[0], point_count, IM_COL32(235, 80, 80, 255), 0, 1.5f);
    draw->AddPolyline(points[1], point_count, IM_COL32(80, 205, 80, 255), 0, 1.5f);
}

//The tanh's dyes, density against wavelength, each scaled to peak at 1, over a reference
//stock's measured ones scaled alike, faint. Where they overlap is the crosstalk.
static void plot_dyes(const PaperDyes& dyes, const PaperDyes* reference)
{
    ImVec2 size(ImGui::GetContentRegionAvail().x, 110.0f);
    ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::Dummy(size);
    auto to_screen = [&](int32_t i, float density)
    {
        return ImVec2(origin.x + (float)i / (float)(spectral_count - 1) * size.x,
                      origin.y + (1.0f - density / 1.05f) * size.y);
    };

    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), IM_COL32(24, 24, 24, 255));
    //every 50 nm from 400
    for(int32_t i = (400 - spectral_lo) / spectral_step; i < spectral_count; i += 50 / spectral_step)
        draw->AddLine(to_screen(i, 0.0f), to_screen(i, 1.05f), IM_COL32(48, 48, 48, 255));

    const ImU32 colors[3] = {IM_COL32(60, 210, 230, 255), IM_COL32(225, 70, 200, 255), IM_COL32(235, 215, 60, 255)};
    const ImU32 faint[3] = {IM_COL32(60, 210, 230, 90), IM_COL32(225, 70, 200, 90), IM_COL32(235, 215, 60, 90)};
    auto plot = [&](const PaperDyes& d, const ImU32* color, float thickness)
    {
        for(int32_t k = 0; k < 3; ++k)
        {
            float peak = 0.0f;
            for(int32_t i = 0; i < spectral_count; ++i) peak = std::max(peak, d.density[i][k]);
            ImVec2 points[spectral_count];
            for(int32_t i = 0; i < spectral_count; ++i)
                points[i] = to_screen(i, d.density[i][k] / std::max(peak, 1e-6f));
            draw->AddPolyline(points, spectral_count, color[k], 0, thickness);
        }
    };
    if(reference) plot(*reference, faint, 1.0f);
    plot(dyes, colors, 1.5f);
}

int main()
{
    glfwSetErrorCallback(glfw_error_callback);
    if(!glfwInit()) return 1;

    const char* glsl_version = "#version 330 core";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "RA5", nullptr, nullptr);
    if(!window) return 1;
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    GLenum err = glewInit();
    if(GLEW_OK != err)
    {
        fprintf(stderr, "Error: %s\n", glewGetErrorString(err));
    }
    fprintf(stdout, "Status: Using GLEW %s\n", glewGetString(GLEW_VERSION));

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    // --- App state ---
    float exposure_slider = 0.0f;
    float contrast_slider = 0.0f;
    float temp_slider = 0.0f;
    float tint_slider = 0.0f;
    float saturation_slider = 0.0f;
    float dmax = 2.7f;
    bool advance_after_export = true;
    float film_gamma_slider = 0.6f;
    float rgamma_slider = 0.0f;
    float bgamma_slider = 0.0f;

    std::vector<glm::vec3> negative;
    std::vector<glm::vec3> positive;
    std::vector<glm::vec3> paper;

    ShaderProgram image_inverter("./shaders/pass-through.vs", "./shaders/invert.fs");
    ShaderProgram image_proccesor("./shaders/pass-through.vs", "./shaders/proccess.fs");
    ShaderProgram display("./shaders/pass-through.vs", "./shaders/display.fs");
    ScreenFillingTri tri;

    //the paper stocks, each baked into its layer curves and its dyes, see stock_lut.hpp
    std::vector<PaperStock> stocks;
    std::vector<StockLut> stock_luts;
    std::vector<Texture> stock_curves;
    std::vector<Texture3D> stock_dyes;
    for(const PaperStock& stock : load_paper_stocks("data/paper"))
    {
        StockLut lut;
        if(!build_stock_lut(stock, "data/densitometer/status_A", lut))
        {
            std::cout << "ERROR::PAPER::STOCK_LUT_FAILED\n" << stock.dir.string() << std::endl;
            continue;
        }
        stocks.push_back(stock);
        //each layer's dye amount
        stock_curves.emplace_back(curve_lut_size, 1, lut.curves.data());

        //a lookup, not an image: mips would blur it, and past the ends it has to hold the
        //curve's D-max and paper white rather than read a border colour
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        stock_dyes.emplace_back(dye_lut_size, lut.dyes.data());
        lut.dyes.clear(); //on the GPU now, the curves stay for the LookTable
        stock_luts.push_back(lut);
    }

    std::vector<glm::mat3> stock_primaries;
    for(const StockLut& lut : stock_luts)
        stock_primaries.push_back(lut.primaries);
    //the tanh's ideal dyes, crossover_dyes, rebuilt when they move: Endura Premier's fit to
    //start (495 / 585 nm, slopes 30 / 40), but with the crossovers at 480 / 580, chosen by eye. Each layer's density goes to its dye amount in the neutral grey, and the table
    //reaches the deepest the D-max slider goes. Their primaries at the tanh's D-max are its
    //colour matrix
    const float tanh_dmax_limit = 4.0f;
    const glm::vec2 default_crossover(480.0f, 580.0f);
    const glm::vec2 default_slope(30.0f, 40.0f);
    glm::vec2 crossover = default_crossover;
    glm::vec2 slope = default_slope;
    glm::vec2 built_crossover(-1.0f);
    glm::vec2 built_slope(-1.0f);
    PaperDyes tanh_dyes;
    //drawn behind them for comparison
    PaperDyes endura_dyes;
    bool have_endura_dyes = load_paper_dyes("data/paper/kodak_endura_premier", "data/densitometer/status_A", endura_dyes);
    glm::vec3 tanh_dye_scale(1.0f);
    float tanh_dye_max = 1.0f;
    std::vector<glm::vec3> tanh_dye_table(dye_lut_size * dye_lut_size * dye_lut_size, glm::vec3(1.0f));
    Texture3D tanh_dye_lut(dye_lut_size, tanh_dye_table.data());

    //the LookTables that carry the dyes into Lightroom, built at export from the current
    //settings, each against the tone curve its profile is written with
    auto tanh_look = [&](const glm::mat3& tanh_primaries)
    {
        return build_look_table(tanh_primaries, paper_tone_curve(dmax * log10_to_ln),
            [&](glm::vec3 positive) { return tanh_print(tanh_dyes, tanh_dye_scale, dmax, positive); });
    };
    auto stock_look = [&](size_t i)
    {
        const StockLut& lut = stock_luts[i];
        return build_look_table(lut.primaries, stock_tone_curve(stocks[i]),
            [&lut](glm::vec3 positive) { return stock_print(lut, positive); });
    };

    //the scan read as Status M taken to Endura Premier's layers, off generic C-41 dyes.
    //Identity if the data won't load
    glm::mat3 scan_to_paper_matrix(1.0f);
    if(!status_m_to_paper("data/paper/kodak_endura_premier", "data/film/negative/generic_a",
        "data/densitometer/status_M", scan_to_paper_matrix))
        std::cout << "ERROR::SCAN::STATUS_M_TO_PAPER_FAILED" << std::endl;
    bool scan_to_paper = false;

    //0 is the tanh curve, the stocks follow
    std::vector<std::string> paper_labels = {"Tanh"};
    for(const PaperStock& stock : stocks)
        paper_labels.push_back(stock.name.substr(4)); //drop the "RA5 " prefix
    std::vector<const char*> paper_items;
    for(const std::string& label : paper_labels)
        paper_items.push_back(label.c_str());
    const int32_t default_paper = 0; //the tanh
    int32_t paper_index = default_paper;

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

        //linear, no auto bright and no white balance: the look is entirely the shaders'
        //job, LibRaw only demosaics. Out in the file's own channels, see below
        LibRaw raw;
        raw.imgdata.params.output_bps = 16;
        raw.imgdata.params.use_camera_wb = 0;
        raw.imgdata.params.use_auto_wb = 0;
        raw.imgdata.params.user_qual = 11; //DHT demosaic
        raw.imgdata.params.fbdd_noiserd = 0;
        raw.imgdata.params.no_auto_bright = 1;
        raw.imgdata.params.output_color = 0; //raw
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
        if(scale < 1.0f / 16.0f) scale = 1.0; //past -4 stops the tag is junk, ignore it
        scale *= 2.0; //correct grey point from 0.09 to 0.18

        int width  = image->width;
        int height = image->height;
        int channels = image->colors;
        uint16_t* data = (uint16_t*)image->data;

        negative.resize(width * height);
        positive.resize(width * height, glm::vec3(0.0f));
        paper.resize(width * height, glm::vec3(0.0f));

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
                rgb = rgb / glm::vec3(65535.0f) * scale;
                //no colour matrix: it would mix the channels' light, and on a negative that
                //mixes its layers' densities before the inversion can separate them. A film
                //scanner's channels are made to read the dyes, so they go through as they
                //are and stand in for the film's layers, which is what the paper assumes
                negative[i] = glm::max(rgb, 1.0e-6f);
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

        //one frame at a time on the image loaded above. changing image_index breaks out
        //of here, and the outer loop reloads
        while(!glfwWindowShouldClose(window))
        {
            glfwPollEvents();

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            int32_t temp = image_index;
            ImGui::Begin("Image Controls");
            ImGui::Text("%s", filename.c_str());
            ImGui::InputInt("Image", &image_index);

            ImGui::SeparatorText("Corrections");
            if(ImGui::Button("Default"))
            {
                film_gamma_slider = 0.6f;
                rgamma_slider = 0.0f;
                bgamma_slider = 0.0f;
            }
            //Vision3's layer gammas from the 50D/250D/200T/500T datasheets (ECN-2, Status M,
            //fit over log E -1 to +1): green about 0.555, red 0.474, blue 0.538. The red and
            //blue sliders scale each layer up to green, log2(0.555 / 0.474) and log2(0.555 / 0.538).
            //C-41 has no datasheet, it develops harder, so it keeps the ratios at a higher gamma
            ImGui::SameLine();
            if(ImGui::Button("Vision3"))
            {
                film_gamma_slider = 0.6f;
                rgamma_slider = 0.23f;
                bgamma_slider = 0.05f;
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
                scan_to_paper = false;
            }
            ImGui::SliderFloat("Exposure", &exposure_slider, -2.0f, 2.0f);
            if(!monochrome)
            {
                ImGui::SliderFloat("Temp", &temp_slider, -1.0, 1.0f);
                ImGui::SliderFloat("Tint", &tint_slider, -1.0f, 1.0f);
                //the preview, PNG and DNG: it is on the scan, before anything else
                ImGui::Checkbox("Status M to Paper", &scan_to_paper);
            }

            ImGui::SeparatorText("Paper Settings");
            if(ImGui::Button("Reset##paper"))
            {
                contrast_slider = 0.0;
                paper_index = default_paper;
                dmax = 2.7f;
                crossover = default_crossover;
                slope = default_slope;
                saturation_slider = 0.0;
            }
            ImGui::Combo("Paper", &paper_index, paper_items.data(), (int)paper_items.size());
            ImGui::SliderFloat("Contrast", &contrast_slider, -1.0, 1.0f);
            if(paper_index == 0)
            {
                ImGui::SliderFloat("D-max", &dmax, 1.6f, tanh_dmax_limit, "%.1f");
                //the format only rounds what is drawn, the value has to be snapped too or
                //two profiles that print the same name can carry different curves
                dmax = roundf(dmax * 10.0f) * 0.1f;
                //snapped like D-max, the profile name carries them
                ImGui::SliderFloat("Y/M Crossover", &crossover.x, 440.0f, 540.0f, "%.0f nm");
                //log, a slope matters by its ratio
                ImGui::SliderFloat("Y/M Slope", &slope.x, 8.0f, 256.0f, "%.0f", ImGuiSliderFlags_Logarithmic);
                ImGui::SliderFloat("M/C Crossover", &crossover.y, 550.0f, 650.0f, "%.0f nm");
                ImGui::SliderFloat("M/C Slope", &slope.y, 8.0f, 256.0f, "%.0f", ImGuiSliderFlags_Logarithmic);
                crossover = glm::round(crossover);
                slope = glm::round(slope);
            }
            else
            {
                //a stock's D-max is its own, green layer above base
                ImGui::Text("D-max %.2f", stocks[paper_index - 1].channels[1].density.back());
            }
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

            //the selected paper's curves, apart from the controls so both stay in view
            ImGui::Begin("Curves");
            ImGui::SeparatorText("Tone Curves");
            plot_paper_curves(paper_index > 0 ? &stock_luts[paper_index - 1] : nullptr, dmax);
            ImGui::SeparatorText("Dye Spectra");
            if(paper_index > 0) plot_dyes(stock_luts[paper_index - 1].spectra, nullptr);
            else plot_dyes(crossover_dyes(crossover, slope), have_endura_dyes ? &endura_dyes : nullptr);
            ImGui::End();

            float exposure = powf(2.0, exposure_slider);
            float contrast = powf(2.0, contrast_slider);
            float film_gamma = film_gamma_slider;
            float saturation = saturation_slider + 1.0f;

            //the exponents put temp roughly on the kelvin curve
            glm::vec3 cmy = glm::vec3(powf(2.0, temp_slider * -0.39f), powf(2.0, tint_slider * 0.5f), powf(2.0, temp_slider * 0.85f));

            //roughly an average film base. Over ten Plustek scans of Vision3 50D, neutralising
            //each scene needs (0.375, 1, 1.319); this keeps a slight lean off neutral
            cmy *= glm::vec3(0.41f, 1.0f, 1.71f);

            if(monochrome)
            {
                cmy = glm::vec3(1.0f);
            }

            glm::vec3 gamma_comp = glm::vec3(powf(2.0f, rgamma_slider), 1.0, powf(2.0f, bgamma_slider));

            //the selected paper's primaries, and how much each layer adds to the print's luminance
            //through them, summing to 1: the layers aren't Rec.2020's channels, so Rec.2020's own
            //luma weights don't apply to them
            if(crossover != built_crossover || slope != built_slope)
            {
                tanh_dyes = crossover_dyes(crossover, slope);
                tanh_dye_scale = solve_grey_dyes(tanh_dyes) / -log10f(0.18f);
                tanh_dye_max = tanh_dmax_limit * std::max(tanh_dye_scale.x, std::max(tanh_dye_scale.y, tanh_dye_scale.z));
                build_dye_lut(tanh_dyes, tanh_dye_max, tanh_dye_table);
                tanh_dye_lut.update(tanh_dye_table.data());
                built_crossover = crossover;
                built_slope = slope;
            }
            glm::mat3 tanh_primaries = dye_primaries(tanh_dyes, tanh_dye_scale * dmax, glm::vec3(dmax));
            glm::mat3 primaries = paper_index > 0 ? stock_primaries[paper_index - 1] : tanh_primaries;
            const glm::vec3 rec2020_luma(0.2627f, 0.6780f, 0.0593f);
            glm::vec3 layer_luma(glm::dot(rec2020_luma, primaries[0]),
                glm::dot(rec2020_luma, primaries[1]), glm::dot(rec2020_luma, primaries[2]));

            //normalise the filter pack against the layers' luma, so colour balance does not
            //drag exposure with it
            cmy /= glm::dot(cmy, layer_luma);

            ImGui::Render();

            int display_w, display_h;
            glfwGetFramebufferSize(window, &display_w, &display_h);

            glUseProgram(image_inverter.shader_program);
            glBindFramebuffer(GL_FRAMEBUFFER, posstive_buffer.fbo);
            glViewport(0, 0, negative_texture.width, negative_texture.height);
            set_uniform(image_inverter, "res", glm::vec2(negative_texture.width, negative_texture.height));
            set_uniform(image_inverter, "film_gamma", film_gamma);
            set_uniform(image_inverter, "cmy", cmy);
            set_uniform(image_inverter, "exposure", exposure);
            set_uniform(image_inverter, "gamma_comp", gamma_comp);
            //one channel, nothing to unmix
            set_uniform(image_inverter, "scan_to_paper", scan_to_paper && !monochrome ? scan_to_paper_matrix : glm::mat3(1.0f));
            glBindTexture(GL_TEXTURE_2D, negative_texture.texture);
            draw(tri);

            glUseProgram(image_proccesor.shader_program);
            glBindFramebuffer(GL_FRAMEBUFFER, paper_buffer.fbo);
            glViewport(0, 0, positive_texture.width, positive_texture.height);
            set_uniform(image_proccesor, "res", glm::vec2(positive_texture.width, positive_texture.height));
            set_uniform(image_proccesor, "saturation", saturation);
            set_uniform(image_proccesor, "contrast", contrast);
            set_uniform(image_proccesor, "dmax", dmax * log10_to_ln);
            set_uniform(image_proccesor, "use_stock", (int32_t)(paper_index > 0));
            set_uniform(image_proccesor, "tanh_dye_scale", tanh_dye_scale);
            set_uniform(image_proccesor, "monochrome", (int32_t)monochrome);
            set_uniform(image_proccesor, "primaries", primaries);
            set_uniform(image_proccesor, "layer_luma", layer_luma);
            set_uniform(image_proccesor, "paper_curves", (int32_t)1);
            set_uniform(image_proccesor, "paper_dyes", (int32_t)2);
            set_uniform(image_proccesor, "lut_size", (float)curve_lut_size);
            set_uniform(image_proccesor, "lut_lo", curve_lut_lo);
            set_uniform(image_proccesor, "lut_hi", curve_lut_hi);
            set_uniform(image_proccesor, "dye_lut_size", (float)dye_lut_size);
            if(paper_index > 0)
            {
                const StockLut& lut = stock_luts[paper_index - 1];
                set_uniform(image_proccesor, "dye_max", lut.dye_max);

                //units 1 and 2, everything else here assumes unit 0 is the active one
                glActiveTexture(GL_TEXTURE1);
                glBindTexture(GL_TEXTURE_2D, stock_curves[paper_index - 1].texture);
                glActiveTexture(GL_TEXTURE2);
                glBindTexture(GL_TEXTURE_3D, stock_dyes[paper_index - 1].texture);
                glActiveTexture(GL_TEXTURE0);
            }
            else
            {
                set_uniform(image_proccesor, "dye_max", tanh_dye_max);
                glActiveTexture(GL_TEXTURE2);
                glBindTexture(GL_TEXTURE_3D, tanh_dye_lut.texture);
                glActiveTexture(GL_TEXTURE0);
            }
            glBindTexture(GL_TEXTURE_2D, positive_texture.texture);
            draw(tri);

            glUseProgram(display.shader_program);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, display_w, display_h);
            set_uniform(display, "res", glm::vec2(display_w, display_h));
            set_uniform(display, "tex_res", glm::vec2(paper_texture.width, paper_texture.height));
            glBindTexture(GL_TEXTURE_2D, paper_texture.texture);
            glGenerateMipmap(GL_TEXTURE_2D); //the window is smaller than the image
            draw(tri);

            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            if(export_profile)
            {
                //contrast stays a develop control, the profile is just the paper curve
                std::string name = paper_profile_name(dmax, crossover, slope);
                write_paper_dcp("output/" + name + ".dcp", name, dmax, tanh_primaries, tanh_look(tanh_primaries));
                std::vector<LookTable> stock_looks;
                for(size_t i = 0; i < stocks.size(); ++i)
                    stock_looks.push_back(stock_look(i));
                write_stock_dcps(stocks, stock_primaries, stock_looks, "output");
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
                //the embedded profile is the selected paper's, so the file opens on it
                std::string profile_name = paper_profile_name(dmax, crossover, slope);
                std::vector<float> tone_curve;
                LookTable look;
                if(paper_index > 0)
                {
                    profile_name = stocks[paper_index - 1].name;
                    tone_curve = stock_tone_curve(stocks[paper_index - 1]);
                    look = stock_look(paper_index - 1);
                }
                else
                {
                    tone_curve = paper_tone_curve(dmax * log10_to_ln);
                    look = tanh_look(primaries);
                }
                write_linear_dng("output/" + filename + ".dng", positive,
                    positive_texture.width, positive_texture.height, profile_name, tone_curve, primaries, look);
            }

            if(advance_after_export && (export_png || export_dng))
            {
                image_index++;
            }

            glfwSwapBuffers(window);

            image_index = fmin(fmax(image_index, 0), paths.size() - 1);
            if(temp != image_index)
                break; //back to the outer loop, which reloads the RAW
        }
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}