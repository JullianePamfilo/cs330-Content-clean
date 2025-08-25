#pragma once
#include <string>
#include <glad/glad.h>

/*
    ShaderManager
    -------------
    Tiny helper I wrote so I don't have to juggle raw shader handles all over the place.
    I keep it super small on purpose: load/link, use, and destroy. That’s it.
*/
class ShaderManager {
public:
    // I load & link a vertex + fragment shader from disk. Returns true if linking succeeded.
    bool Load(const std::string& vertPath, const std::string& fragPath);

    // When I want this shader active, I just call Use().
    void Use() const { glUseProgram(program_); }

    // Sometimes I still need the raw program id (for glUniform calls done elsewhere).
    GLuint Program() const { return program_; }

    // I’m a good citizen: delete the program when I’m done.
    void Destroy();

private:
    GLuint program_ = 0;

    // Internals I keep to myself:
    static std::string LoadTextFile(const std::string& path);
    static GLuint Compile(GLenum type, const std::string& src);
};
