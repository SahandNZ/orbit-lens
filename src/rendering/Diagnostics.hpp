#pragma once
#include <glad/gl.h>
#include <glm/vec2.hpp>
#include <array>
#include <fstream>
#include <vector>
#include <algorithm>
#include <iostream>

namespace orbit {
inline void capture(glm::ivec2 size) {
    std::vector<unsigned char> pixels(size.x * size.y * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, size.x, size.y, GL_BGR, GL_UNSIGNED_BYTE, pixels.data());
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    std::array<unsigned char, 18> header{};
    header[2] = 2;
    header[12] = size.x % 256;
    header[13] = size.x / 256;
    header[14] = size.y % 256;
    header[15] = size.y / 256;
    header[16] = 24;
    std::ofstream frame("orbitlens.tga", std::ios::binary);
    frame.exceptions(std::ios::failbit | std::ios::badbit);
    frame.write(reinterpret_cast<const char*>(header.data()), header.size());
    frame.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
}
} // namespace orbit
