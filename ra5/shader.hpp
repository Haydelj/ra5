#pragma once
#include "stdafx.hpp"

uint32_t load_shader(const char* filename, GLenum type)
{
	std::ifstream file(filename, std::ios::binary);
	std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	const char* text = source.c_str();

	uint32_t shader = glCreateShader(type);
	glShaderSource(shader, 1, &text, NULL);
	glCompileShader(shader);

	int success;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if(!success)
	{
		char log[512];
		glGetShaderInfoLog(shader, 512, NULL, log);
		printf("%s failed to compile:\n%s\n", filename, log);
	}
	return shader;
}

uint32_t load_program(const char* vs_name, const char* fs_name)
{
	uint32_t vs = load_shader(vs_name, GL_VERTEX_SHADER);
	uint32_t fs = load_shader(fs_name, GL_FRAGMENT_SHADER);

	uint32_t program = glCreateProgram();
	glAttachShader(program, vs);
	glAttachShader(program, fs);
	glLinkProgram(program);

	//the program keeps what it linked
	glDeleteShader(vs);
	glDeleteShader(fs);
	return program;
}

void set_uniform(uint32_t program, const char* name, int32_t v)
{
	glUseProgram(program);
	glUniform1i(glGetUniformLocation(program, name), v);
}

void set_uniform(uint32_t program, const char* name, float v)
{
	glUseProgram(program);
	glUniform1f(glGetUniformLocation(program, name), v);
}

void set_uniform(uint32_t program, const char* name, const glm::vec2& v)
{
	glUseProgram(program);
	glUniform2f(glGetUniformLocation(program, name), v.x, v.y);
}

void set_uniform(uint32_t program, const char* name, const glm::vec3& v)
{
	glUseProgram(program);
	glUniform3f(glGetUniformLocation(program, name), v.x, v.y, v.z);
}

//one triangle covering the screen, so a fragment shader runs once per pixel
uint32_t create_screen_tri()
{
	constexpr float vertices[] =
	{
		-1.0f, -1.0f, 0.0f,
		-1.0f,  3.0f, 0.0f,
		 3.0f, -1.0f, 0.0f
	};

	uint32_t vbo, vao;
	glGenBuffers(1, &vbo);
	glGenVertexArrays(1, &vao);

	//the attribute pointer is recorded into whichever vao is bound, so bind it first
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	return vao;
}

void draw(uint32_t tri)
{
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	glBindVertexArray(tri);
	glDrawArrays(GL_TRIANGLES, 0, 3);
}

struct Texture
{
	uint32_t id = 0;
	uint32_t width = 0;
	uint32_t height = 0;
};

//mipmapped since the window is smaller than the image
Texture create_texture(uint32_t width, uint32_t height, GLenum internal_format, GLenum format, GLenum type, const void* data)
{
	Texture texture;
	texture.width = width;
	texture.height = height;

	glGenTextures(1, &texture.id);
	glBindTexture(GL_TEXTURE_2D, texture.id);
	//the margin around the image in the window, white like a print's
	constexpr float border[] = {1.0f, 1.0f, 1.0f, 1.0f};
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1); //an odd width of 16 bit RGB isn't 4 byte aligned
	glTexImage2D(GL_TEXTURE_2D, 0, internal_format, width, height, 0, format, type, data);
	glGenerateMipmap(GL_TEXTURE_2D);
	return texture;
}

//uploaded as is, the GPU normalises to 0..1. B&W is read as grey through the swizzle
Texture create_texture_16(uint32_t width, uint32_t height, uint32_t channels, const uint16_t* data)
{
	if(channels == 3)
		return create_texture(width, height, GL_RGB16, GL_RGB, GL_UNSIGNED_SHORT, data);

	Texture texture = create_texture(width, height, GL_R16, GL_RED, GL_UNSIGNED_SHORT, data);
	constexpr GLint grey[] = {GL_RED, GL_RED, GL_RED, GL_ONE};
	glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, grey);
	return texture;
}

void delete_texture(Texture& texture)
{
	glDeleteTextures(1, &texture.id);
	texture = Texture();
}

uint32_t create_framebuffer(const Texture& target)
{
	uint32_t fbo;
	glGenFramebuffers(1, &fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target.id, 0);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	return fbo;
}
