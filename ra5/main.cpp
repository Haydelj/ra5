#include "stdafx.hpp"

#include "lodepng.h"

namespace fs = std::filesystem;

#include "shader.hpp"
#include "color.hpp"
#include "dng.hpp"

static void glfw_error_callback(int error, const char* description)
{
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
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

        //linear, XYZ out, no auto bright and no white balance: the look is entirely
        //the shaders' job, LibRaw only demosaics
        LibRaw raw;
        raw.imgdata.params.output_bps = 16;
        raw.imgdata.params.use_camera_wb = 0;
        raw.imgdata.params.use_auto_wb = 0;
        raw.imgdata.params.user_qual = 11; //DHT demosaic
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

            //the exponents put temp roughly on the kelvin curve
            glm::vec3 cmy = glm::vec3(powf(2.0, temp_slider * -0.39f), powf(2.0, tint_slider * 0.5f), powf(2.0, temp_slider * 0.85f));

            if(!film_emu)
            {
                //roughly an average film base, which the emulation would otherwise supply
                cmy *= glm::vec3(0.6f, 1.0, 1.8f);
            }

            if(monochrome)
            {
                cmy = glm::vec3(1.0f);
            }

            glm::vec3 gamma_comp = glm::vec3(powf(2.0f, rgamma_slider), 1.0, powf(2.0f, bgamma_slider));

            //normalise the filter pack against Rec.2020 luma, so colour balance does not
            //drag exposure with it
            cmy /= glm::dot(cmy, glm::vec3(0.2627, 0.6780, 0.0593));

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
            glGenerateMipmap(GL_TEXTURE_2D); //the window is smaller than the image
            draw(tri);

            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            if(export_profile)
            {
                //contrast stays a develop control, the profile is just the paper curve
                write_paper_dcp("output/" + paper_profile_name(dmax) + ".dcp", dmax);
                write_stock_dcps("data/paper", "output");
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