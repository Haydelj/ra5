#pragma once
#include "stdafx.hpp"

struct Shader
{
	uint32_t shader;

	Shader(const char* filename, GLenum type)
	{
		std::ifstream file(filename, std::ios::binary | std::ios::ate);
		std::streamsize size = file.tellg();
		file.seekg(0, std::ios::beg);

		std::vector<char> data;
		data.resize(size);
		if(file.read(data.data(), size))
		{
			data.push_back('\0');
			const char* source = data.data();

			shader = glCreateShader(type);
			glShaderSource(shader, 1, &source, NULL);
			glCompileShader(shader);

			int  success;
			char infoLog[512];
			glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

			if(!success)
			{
				glGetShaderInfoLog(shader, 512, NULL, infoLog);
				std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
			}
		}
	}

	~Shader()
	{
		glDeleteShader(shader);
	}
};

struct ShaderProgram
{
	Shader vs;
	Shader fs;
	uint32_t shader_program;

	ShaderProgram(const char* vs_name, const char* fs_name) : 
		vs(vs_name, GL_VERTEX_SHADER), fs(fs_name, GL_FRAGMENT_SHADER)
	{
		shader_program = glCreateProgram();
		glAttachShader(shader_program, vs.shader);
		glAttachShader(shader_program, fs.shader);
		glLinkProgram(shader_program);
	}
};

void set_uniform(const ShaderProgram& program, const char* name, const float v)
{
	int location = glGetUniformLocation(program.shader_program, name);
	glUseProgram(program.shader_program);
	glUniform1f(location, v);
}

void set_uniform(const ShaderProgram& program, const char* name, const glm::vec2& v)
{
	int location = glGetUniformLocation(program.shader_program, name);
	glUseProgram(program.shader_program);
	glUniform2f(location, v.x, v.y);
}

void set_uniform(const ShaderProgram& program, const char* name, const glm::vec3& v)
{
	int location = glGetUniformLocation(program.shader_program, name);
	glUseProgram(program.shader_program);
	glUniform3f(location, v.x, v.y, v.z);
}

void set_uniform(const ShaderProgram& program, const char* name, const glm::mat3& v)
{
	int location = glGetUniformLocation(program.shader_program, name);
	glUseProgram(program.shader_program);
	glUniformMatrix3fv(location, 1, GL_FALSE, &v[0][0]); //glm is column major, as GLSL
}

void set_uniform(const ShaderProgram& program, const char* name, const int32_t v)
{
	int location = glGetUniformLocation(program.shader_program, name);
	glUseProgram(program.shader_program);
	glUniform1i(location, v);
}

struct ScreenFillingTri
{
	uint32_t vbo;
	uint32_t vao;

	ScreenFillingTri()
	{
		constexpr float vertices[] =
		{
		   -1.0f, -1.0f, 0.0f,
		   -1.0f,  3.0f, 0.0f,
			3.0f, -1.0f, 0.0f
		};

		glGenBuffers(1, &vbo);
		glGenVertexArrays(1, &vao);

		//the attribute pointer is recorded into whichever vao is bound, so bind it first
		glBindVertexArray(vao);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);
	}
};

void draw(const ScreenFillingTri& tri)
{
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	glBindVertexArray(tri.vao);
	glDrawArrays(GL_TRIANGLES, 0, 3);
}

struct Texture
{
	uint32_t texture;
	uint32_t width;
	uint32_t height;

	Texture(uint32_t width, uint32_t height, const glm::vec3* data) : width(width), height(height)
	{
		glGenTextures(1, &texture);
		glBindTexture(GL_TEXTURE_2D, texture);

		// set the texture wrapping/filtering options (on the currently bound texture object)
		// If using GL_CLAMP_TO_BORDER, specify the border color
		float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f}; // black
		glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, width, height, 0, GL_RGB, GL_FLOAT, data);
		glGenerateMipmap(GL_TEXTURE_2D);
	}
};

//A lookup table, not an image: no mips to blur it, and clamped so the ends hold rather
//than read a border colour.
struct Texture3D
{
	uint32_t texture;
	uint32_t size;

	Texture3D(uint32_t size, const glm::vec3* data) : size(size)
	{
		glGenTextures(1, &texture);
		glBindTexture(GL_TEXTURE_3D, texture);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexImage3D(GL_TEXTURE_3D, 0, GL_RGB32F, size, size, size, 0, GL_RGB, GL_FLOAT, data);
	}

	void update(const glm::vec3* data)
	{
		glBindTexture(GL_TEXTURE_3D, texture);
		glTexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, 0, size, size, size, GL_RGB, GL_FLOAT, data);
	}
};

void copy(glm::vec3* dst, const Texture& texture)
{
	glBindTexture(GL_TEXTURE_2D, texture.texture);
	glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_FLOAT, dst);
}

struct FrameBuffer
{
	uint32_t fbo;

	FrameBuffer()
	{
		glGenFramebuffers(1, &fbo);
	}

	~FrameBuffer()
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glDeleteFramebuffers(1, &fbo);
	}
};

void attach(const FrameBuffer& framebuffer, const Texture& texture)
{
	glBindFramebuffer(GL_FRAMEBUFFER, framebuffer.fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture.texture, 0);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}