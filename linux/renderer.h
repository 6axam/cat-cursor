#pragma once
#include "rig.h"
#include <epoxy/gl.h>
#include <stdexcept>
#include <string>

namespace pet {
inline RigFrame buildFrame(const Animator& a, const Style& s) {
    return Rig::Build(a.pose, s, a.heading + a.spin(), a.eyes(),
                      a.act == Act::loading ? frac(a.time * 1.1f) : -1, a.time);
}

// The shader consumes the original five vec4s per bone in std140 layout.
static_assert(sizeof(Prim) == 80 && sizeof(Uniforms) == 256);
class Renderer {
    GLuint program = 0, buffer = 0, vao = 0;
    static GLuint compile(GLenum type, const char* code) {
        GLuint id = glCreateShader(type);
        glShaderSource(id, 1, &code, nullptr);
        glCompileShader(id);
        GLint ok;
        glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char message[4096]{};
            glGetShaderInfoLog(id, sizeof message, nullptr, message);
            glDeleteShader(id);
            throw std::runtime_error(message);
        }
        return id;
    }

  public:
    void init() {
        const char* fragment =
#include "shader.inc"
            ;
        const char* vertex = R"(#version 330 core
void main() {
    vec2 p=vec2(gl_VertexID & 2, (gl_VertexID << 1) & 2);
    gl_Position=vec4(p*2.0-1.0,0.0,1.0);
})";
        auto vs = compile(GL_VERTEX_SHADER, vertex);
        auto fs = compile(GL_FRAGMENT_SHADER, fragment);
        program = glCreateProgram();
        glAttachShader(program, vs);
        glAttachShader(program, fs);
        glLinkProgram(program);
        glDeleteShader(vs);
        glDeleteShader(fs);
        GLint ok;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok) {
            char message[4096]{};
            glGetProgramInfoLog(program, sizeof message, nullptr, message);
            throw std::runtime_error(message);
        }
        glUniformBlockBinding(program, glGetUniformBlockIndex(program, "Scene"), 0);
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &buffer);
        glBindBuffer(GL_UNIFORM_BUFFER, buffer);
        glBufferData(GL_UNIFORM_BUFFER, sizeof(Uniforms) + 100 * sizeof(Prim), nullptr, GL_STREAM_DRAW);
    }
    void draw(const RigFrame& f, int width, int height) {
        if (!program) init();
        if (f.prims.empty() || f.prims.size() > 100) throw std::runtime_error("Invalid rig");
        auto u = f.u;
        u.view.x = width / Rig::CanvasW;
        u.view.y = height;
        glViewport(0, 0, width, height);
        glDisable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_SCISSOR_TEST);
        glUseProgram(program);
        glBindVertexArray(vao);
        glBindBufferBase(GL_UNIFORM_BUFFER, 0, buffer);
        glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof u, &u);
        glBufferSubData(GL_UNIFORM_BUFFER, sizeof u, f.prims.size() * sizeof(Prim), f.prims.data());
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glBindVertexArray(0);
        glUseProgram(0);
    }
    void release() {
        glDeleteBuffers(1, &buffer);
        glDeleteVertexArrays(1, &vao);
        if (program) glDeleteProgram(program);
        program = vao = buffer = 0;
    }
};
} // namespace pet
