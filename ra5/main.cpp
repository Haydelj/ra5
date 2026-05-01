#include "stdafx.hpp"

#define STB_IMAGE_IMPLEMENTATION
#define TINY_DNG_LOADER_IMPLEMENTATION
#include "tiny_dng_loader.h"
#include "lodepng.h"
#include "libraw/libraw.h"

namespace fs = std::filesystem;

#include "shader.hpp"

static void glfw_error_callback(int error, const char* description)
{
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

const static glm::vec3 d65_xyz = glm::vec3(0.9505f, 1.0000f, 1.0890f);

const static glm::mat3 rec709_to_xyz = glm::transpose(glm::mat3(
    0.412453f, 0.357580f, 0.180423f,  // row 0
    0.212671f, 0.715160f, 0.072169f,  // row 1
    0.019334f, 0.119193f, 0.950227f   // row 2
));

const static glm::mat3 xyz_to_rec709 = glm::transpose(glm::mat3(
     3.2406f, -1.5372f, -0.4986f,
    -0.9689f,  1.8758f,  0.0415f,
     0.0557f, -0.2040f,  1.0570f
));

// Rec.2020 → XYZ (D65)
const static glm::mat3 rec2020_to_xyz = glm::transpose(glm::mat3(
    0.63695351f, 0.14461919f, 0.16885585f,
    0.26269834f, 0.67800877f, 0.05929290f,
    0.00000000f, 0.02807314f, 1.06082723f
));

const static glm::mat3 xyz_to_rec2020 = glm::transpose(glm::mat3(
    1.71666343f, -0.35567332f, -0.25336809f,
   -0.66667384f,  1.61645574f,  0.01576830f,
    0.01764248f, -0.04973099f,  0.94224328f
));

const static glm::mat3 rec2020_to_rec709 = xyz_to_rec709 * rec2020_to_xyz;
const static glm::mat3 rec709_to_rec2020 = xyz_to_rec2020 * rec709_to_xyz;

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

    glm::vec4 clear_color = glm::vec4(0.5f, 0.1f, 0.1f, 1.0f);

    // --- App state ---
    float exposure_slider = 0.0f;
    float film_exposure_slider = 0.0f;
    float contrast_slider = 0.0f;
    float temp_slider = 0.0f;
    float tint_slider = 0.0f;
    float saturation_slider = 0.0f;
    float dmax_slider = 12.0f;
    float rgamma_slider = 0.0f;
    float bgamma_slider = 0.0f;
    bool film_emu = false;

    std::vector<glm::vec3> negative;
    std::vector<glm::vec3> positive;

    ShaderProgram image_proccesor("./shaders/proccess.vs", "./shaders/proccess.fs");
    ShaderProgram display("./shaders/display.vs", "./shaders/display.fs");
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

        int width  = image->width;
        int height = image->height;
        int channels = image->colors;
        uint16_t* data = (uint16_t*)image->data;

        negative.resize(width * height);
        positive.resize(width * height, glm::vec3(0.0f));

        //Monochrome
        if (channels == 1)
        {
            monochrome = true;
            for (uint32_t i = 0; i < (uint32_t)(width * height); ++i) {
                negative[i] = glm::vec3(data[i]) / glm::vec3(65535.0f) * 2.0f;
            }
        }
        else
        {
            monochrome = false;
            for (uint32_t i = 0; i < (uint32_t)(width * height); ++i) {
                glm::vec3 rgb(data[i * channels + 0], data[i * channels + 1], data[i * channels + 2]); // R, G, B (ignore img[i][3] = G2)
                negative[i] = xyz_to_rec2020 * (rgb / glm::vec3(65535.0f)) * 2.0f;
            }
        }

        LibRaw::dcraw_clear_mem(image);
        raw.recycle();

        Texture negative_texture(width, height, negative.data());
        Texture positive_texture(width, height, positive.data());
        FrameBuffer framebuffer;
        attach(framebuffer, positive_texture);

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
            if(ImGui::Button("Save"))
            {
                copy(positive.data(), positive_texture);

                std::vector<uint8_t> png_data;
                png_data.resize(positive.size() * 3);
                for(uint32_t i = 0; i < positive.size(); ++i)
                {
                    glm::vec3 color = positive[i];
                    png_data[i * 3 + 0] = (uint16_t)(color.r * 0xff + 0.5f);
                    png_data[i * 3 + 1] = (uint16_t)(color.g * 0xff + 0.5f);
                    png_data[i * 3 + 2] = (uint16_t)(color.b * 0xff + 0.5f);
                }
                lodepng::encode(("output/" + filename + ".png").c_str(), (uint8_t*)png_data.data(), positive_texture.width, positive_texture.height, LCT_RGB, 8);
                image_index++;
            }
            ImGui::SameLine();
            ImGui::Text("%s", filename.c_str());
            ImGui::InputInt("Image", &image_index);
            ImGui::Checkbox("Film Emulation", &film_emu);
            if(film_emu)
            {
                ImGui::SeparatorText("Film Settings");
                ImGui::SliderFloat("Film Exposure", &film_exposure_slider, -3.0f, 3.0f);
            }

            ImGui::SeparatorText("Paper Settings");
            ImGui::SliderFloat("Exposure", &exposure_slider, -2.0f, 2.0f);
            ImGui::SliderFloat("Contrast", &contrast_slider, -1.0, 1.0f);

            if(!monochrome)
            {
                ImGui::Separator();
                ImGui::SliderFloat("Temp", &temp_slider, -1.0, 1.0f);
                ImGui::SliderFloat("Tint", &tint_slider, -1.0f, 1.0f);
                ImGui::SliderFloat("Saturation", &saturation_slider, -1.0f, 1.0f);
            }

            ImGui::Separator();
            if(ImGui::Button("Default"))
            {
                rgamma_slider = 0.0f;
                bgamma_slider = 0.0f;
            }
            ImGui::SameLine();
            if(ImGui::Button("Vision3"))
            {
                rgamma_slider = 0.2f;
                bgamma_slider = 0.1f;
            }
            ImGui::SliderFloat("Red Gamma", &rgamma_slider, -1.0, 1.0);
            ImGui::SliderFloat("Blue Gamma", &bgamma_slider, -1.0, 1.0);
            ImGui::SliderFloat("DMax", &dmax_slider, 8.0, 16.0f);


            ImGui::End();

            float film_exposure = powf(2.0, film_exposure_slider);

            float exposure = powf(2.0, exposure_slider);
            float contrast = powf(2.0, contrast_slider);
            float saturation = saturation_slider + 1.0f;
            glm::vec3 cmy = glm::vec3(1.0f, powf(2.0, tint_slider), powf(2.0, temp_slider));
            
            if(!film_emu)
            {
                cmy *= glm::vec3(0.6f, 1.0, 1.8f);
            }

            if(monochrome)
            {
                cmy = glm::vec3(1.0f);
                contrast /= 0.65f;
            }
            else
            {
                contrast /= 0.60f;
            }


            glm::vec3 gamma_comp = glm::vec3(powf(2.0f, rgamma_slider), 1.0, powf(2.0f, bgamma_slider));
            cmy /= glm::dot(cmy, glm::vec3(0.2627, 0.6780, 0.0593));

            // Render
            ImGui::Render();

            int display_w, display_h;
            glfwGetFramebufferSize(window, &display_w, &display_h);

            glUseProgram(image_proccesor.shader_program);
            glBindFramebuffer(GL_FRAMEBUFFER, framebuffer.fbo);
            glViewport(0, 0, negative_texture.width, negative_texture.height);
            set_uniform(image_proccesor, "res", glm::vec2(negative_texture.width, negative_texture.height));
            set_uniform(image_proccesor, "use_film_emu", (int32_t)film_emu);
            set_uniform(image_proccesor, "film_exposure", film_exposure);
            set_uniform(image_proccesor, "cmy", cmy);
            set_uniform(image_proccesor, "exposure", exposure);
            set_uniform(image_proccesor, "contrast", contrast);
            set_uniform(image_proccesor, "gamma_comp", gamma_comp);
            set_uniform(image_proccesor, "saturation", saturation);
            set_uniform(image_proccesor, "dmax", dmax_slider * 0.693f);
            glBindTexture(GL_TEXTURE_2D, negative_texture.texture);
            draw(tri);

            glUseProgram(display.shader_program);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, display_w, display_h);
            set_uniform(display, "res", glm::vec2(display_w, display_h));
            set_uniform(display, "tex_res", glm::vec2(positive_texture.width, positive_texture.height));
            glBindTexture(GL_TEXTURE_2D, positive_texture.texture);
            glGenerateMipmap(GL_TEXTURE_2D);
            draw(tri);

            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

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