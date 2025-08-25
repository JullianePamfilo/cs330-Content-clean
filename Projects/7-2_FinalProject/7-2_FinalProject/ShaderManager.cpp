#include "ShaderManager.h"

#include <fstream>
#include <sstream>
#include <iostream>

/*
    I read a whole text file into a std::string.
    If the file can’t be opened, I log it and return an empty string
    so callers can decide how to handle it.
*/
std::string ShaderManager::LoadTextFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        std::cerr << "[Shader] Could not open: " << path << "\n";
        return {};
    }
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

/*
    I compile a shader of the given type from a source string.
    If compilation fails, I dump the driver’s log so I can fix the
    GLSL quickly.
*/
GLuint ShaderManager::Compile(GLenum type, const std::string& src) {
    GLuint s = glCreateShader(type);
    const char* cstr = src.c_str();
    glShaderSource(s, 1, &cstr, nullptr);
    glCompileShader(s);

    GLint ok = GL_FALSE;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        GLsizei len = 0;
        glGetShaderInfoLog(s, static_cast<GLsizei>(sizeof(log)), &len, log);
        std::cerr << "[Shader] Compile error ("
            << (type == GL_VERTEX_SHADER ? "vertex" : "fragment")
            << "): " << log << std::endl;
    }
    return s;
}

/*
    I load, compile, and link a vertex + fragment shader pair.
    If linking fails, I print the program log so I know what went wrong.
*/
bool ShaderManager::Load(const std::string& vertPath, const std::string& fragPath) {
    // 1) Read files
    std::string vsrc = LoadTextFile(vertPath);
    std::string fsrc = LoadTextFile(fragPath);

    // Early sanity check – empty source means the file didn’t load
    if (vsrc.empty() || fsrc.empty()) {
        std::cerr << "[Shader] Empty source (check file paths)."
            << "\n  VS: " << vertPath
            << "\n  FS: " << fragPath << std::endl;
        return false;
    }

    // 2) Compile
    GLuint vs = Compile(GL_VERTEX_SHADER, vsrc);
    GLuint fs = Compile(GL_FRAGMENT_SHADER, fsrc);

    // 3) Link
    program_ = glCreateProgram();
    glAttachShader(program_, vs);
    glAttachShader(program_, fs);
    glLinkProgram(program_);

    GLint ok = GL_FALSE;
    glGetProgramiv(program_, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        GLsizei len = 0;
        glGetProgramInfoLog(program_, static_cast<GLsizei>(sizeof(log)), &len, log);
        std::cerr << "[Shader] Program link error: " << log << std::endl;
    }

    // 4) Cleanup shader objects (the program keeps its own copy)
    glDeleteShader(vs);
    glDeleteShader(fs);

    return ok == GL_TRUE;
}

/*
    When I’m done with this shader program, I delete it.
    (Calling Destroy() twice is safe – I guard with program_ != 0.)
*/
void ShaderManager::Destroy() {
    if (program_) {
        glDeleteProgram(program_);
        program_ = 0;
    }
}
