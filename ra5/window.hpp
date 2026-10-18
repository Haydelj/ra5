#pragma once
#include "stdafx.hpp"
#include "shader.hpp"
#include "inverter.hpp"

static void glfw_error_callback(int error, const char* description)
{
	fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

GLFWwindow* open_window(const char* title, int width, int height)
{
	glfwSetErrorCallback(glfw_error_callback);
	if(!glfwInit()) return nullptr;

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow* window = glfwCreateWindow(width, height, title, nullptr, nullptr);
	if(!window) return nullptr;
	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);

	GLenum err = glewInit();
	if(GLEW_OK != err)
	{
		fprintf(stderr, "Error: %s\n", glewGetErrorString(err));
	}

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	ImGui::StyleColorsDark();
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 330 core");
	return window;
}

void close_window(GLFWwindow* window)
{
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
	glfwDestroyWindow(window);
	glfwTerminate();
}

//inverts the negative and prints it through the paper lookup into fbo, width x height, fitted
//at its own aspect. margin scales the image down inside it, 1 fills it. display's inversion
//is set with set_invert
void print(uint32_t display, uint32_t tri, const Texture& negative, uint32_t paper, uint32_t fbo, int width, int height, float margin)
{
	glUseProgram(display);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glViewport(0, 0, width, height);
	set_uniform(display, "res", glm::vec2(width, height));
	set_uniform(display, "tex_res", glm::vec2(negative.width, negative.height));
	set_uniform(display, "margin", margin);
	set_uniform(display, "lut_range", glm::vec2(lut_lo, lut_hi));
	set_uniform(display, "lut_size", (float)lut_size);
	set_uniform(display, "negative", 0);
	set_uniform(display, "paper", 1);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_3D, paper);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, negative.id);
	draw(tri);
}

//prints the negative into the window, with a margin of paper around it
void present(GLFWwindow* window, uint32_t display, uint32_t tri, const Texture& negative, uint32_t paper)
{
	int display_w, display_h;
	glfwGetFramebufferSize(window, &display_w, &display_h);
	print(display, tri, negative, paper, 0, display_w, display_h, 1.2f);
}

void begin_ui()
{
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();
}

//draws the UI over the image and shows the frame
void end_ui(GLFWwindow* window)
{
	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	glfwSwapBuffers(window);
}
