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

const static glm::mat3 rec709_to_xyz = glm::mat3(
    glm::vec3(0.412453f, 0.212671f, 0.019334f),
    glm::vec3(0.357580f, 0.715160f, 0.119193f),
    glm::vec3(0.180423f, 0.072169f, 0.950227f)
);

const static glm::mat3 xyz_to_rec709 = glm::mat3(
    glm::vec3(3.2406f, -0.9689f, 0.0557f),
    glm::vec3(-1.5372f, 1.8758f, -0.2040f),
    glm::vec3(-0.4986f, 0.0415f, 1.0570f)
);

const static glm::mat3 rec2020_to_xyz = glm::mat3(
    glm::vec3(0.63695351, 0.26269834, 0.00000000),
    glm::vec3(0.14461919, 0.67800877, 0.02807314),
    glm::vec3(0.16885585, 0.05929290, 1.06082723)
);

const static glm::mat3 xyz_to_rec2020 = glm::mat3(
    glm::vec3(1.71666343, -0.66667384, 0.01764248),
    glm::vec3(-0.35567332, 1.61645574, 0.01576830),
    glm::vec3(-0.25336809, 0.01576830, 0.94224328)
);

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
    float contrast_slider = 0.0f;
    float temp_slider = 0.0f;
    float tint_slider = 0.0f;
    float saturation_slider = 0.0f;
    float dmax_slider = 12.0f;
    bool use_gc = false;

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

        //LibRaw configuration
        raw.imgdata.params.output_bps = 16;
        raw.imgdata.params.no_auto_bright = 1;
        raw.imgdata.params.use_camera_wb    = 0;
        raw.imgdata.params.use_auto_wb      = 0;
        raw.imgdata.params.user_mul[0]   = 1.0f;
        raw.imgdata.params.user_mul[1]   = 1.0f;
        raw.imgdata.params.user_mul[2]   = 1.0f;
        raw.imgdata.params.user_mul[3]   = 1.0f;        
        raw.imgdata.params.output_color     = 0; //Raw
        raw.imgdata.params.gamm[0]          = 1.0f;
        raw.imgdata.params.gamm[1]          = 1.0f;

        if (raw.open_file(filepath.c_str()) != LIBRAW_SUCCESS) {
            printf("Failed to open %s\n", filepath.c_str());
            continue;
        }
        if (raw.unpack() != LIBRAW_SUCCESS) {
            printf("Failed to unpack %s\n", filepath.c_str());
            continue;
        }
        raw.raw2image();
        ushort (*img)[4] = raw.imgdata.image;

        int width  = raw.imgdata.sizes.iwidth;
        int height = raw.imgdata.sizes.iheight;

        negative.resize(width * height);
        positive.resize(width * height, glm::vec3(0.0f));


        //Monochrome
        if (raw.imgdata.idata.colors == 1) 
        {
            monochrome = true;

            raw.dcraw_process();
            int errcode;
            libraw_processed_image_t* image = raw.dcraw_make_mem_image(&errcode);

            uint16_t* data = (uint16_t*)image->data;
            for (uint32_t i = 0; i < (uint32_t)(width * height); ++i) {
                negative[i] = glm::vec3(data[i]) / glm::vec3(65535.0f) * 2.0f;
            }

            LibRaw::dcraw_clear_mem(image);
        }
        else
        {
            monochrome = false;

            glm::mat3 cc;
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    cc[j][i] = raw.imgdata.color.cam_xyz[i][j];

            glm::mat3 forward_matrix = glm::inverse(cc);
            glm::mat3 inv   = glm::inverse(forward_matrix);
            glm::vec3 scale = inv * d65_xyz;
            forward_matrix[0] *= scale.x;
            forward_matrix[1] *= scale.y;
            forward_matrix[2] *= scale.z;

            raw.dcraw_process();
            //int errcode;
            //libraw_processed_image_t* image = raw.dcraw_make_mem_image(&errcode);

            

            for (uint32_t i = 0; i < (uint32_t)(width * height); ++i) {
                glm::vec3 rgb(img[i][0], img[i][1], img[i][2]); // R, G, B (ignore img[i][3] = G2)
                negative[i] = xyz_to_rec2020 * forward_matrix * (rgb / glm::vec3(65535.0f) * 2.0f);
            }

        }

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

            ImGui::Separator();
            ImGui::SliderFloat("Exposure", &exposure_slider, -3.0f, 3.0f);
            ImGui::SliderFloat("Contrast", &contrast_slider, -1.0, 1.0f);

            if(!monochrome)
            {
                ImGui::Separator();
                ImGui::SliderFloat("Temp", &temp_slider, -1.0, 1.0f);
                ImGui::SliderFloat("Tint", &tint_slider, -1.0f, 1.0f);
                ImGui::SliderFloat("Saturation", &saturation_slider, -1.0f, 1.0f);
            }

            ImGui::Separator();
            ImGui::SliderFloat("DMAX", &dmax_slider, 8.0, 16.0f);

            ImGui::End();

            float exposure = powf(2.0, -exposure_slider);
            float contrast = powf(2.0, contrast_slider);
            float saturation = saturation_slider + 1.0f;
            glm::vec3 cmy = glm::vec3(0.5f, powf(2.0, tint_slider * 0.5f - 0.3), powf(2.0, temp_slider * 0.5f + 0.3));
            cmy /= glm::dot(cmy, glm::vec3(0.2627, 0.6780, 0.0593));
            if(monochrome)
            {
                contrast *= 0.5f;
                cmy = glm::vec3(1.0f);
            }

            // Render
            ImGui::Render();

            int display_w, display_h;
            glfwGetFramebufferSize(window, &display_w, &display_h);

            glUseProgram(image_proccesor.shader_program);
            glBindFramebuffer(GL_FRAMEBUFFER, framebuffer.fbo);
            glViewport(0, 0, negative_texture.width, negative_texture.height);
            set_uniform(image_proccesor, "res", glm::vec2(negative_texture.width, negative_texture.height));
            set_uniform(image_proccesor, "cmy", cmy);
            set_uniform(image_proccesor, "exposure", exposure);
            set_uniform(image_proccesor, "contrast", contrast);
            set_uniform(image_proccesor, "saturation", saturation);
            set_uniform(image_proccesor, "dmax", dmax_slider * 0.693f);
            set_uniform(image_proccesor, "use_gc", (int32_t)use_gc);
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