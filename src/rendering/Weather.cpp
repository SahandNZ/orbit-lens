#include "Weather.hpp"
#include <utility>
#include <iostream>

namespace orbit {
Weather::~Weather() {
    glDeleteTextures(3, textures.data());
}
void Weather::update() {
    auto result = source.poll(clouds || rain, std::exchange(refresh, false));
    if (!result)
        return;
    failed = false;
    const Raster* maps[] = {&result->today, &result->previous, &result->precipitation};
    for (int i = 0; i < 3; ++i) {
        auto& layer = *maps[i];
        if (layer.pixels.empty()) {
            failed = true;
            continue;
        }
        if (!textures[i])
            glGenTextures(1, &textures[i]);
        glBindTexture(GL_TEXTURE_2D, textures[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, layer.width, layer.height, 0, GL_RGBA,
                     GL_UNSIGNED_BYTE, layer.pixels.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
        dates[i] = layer.date;
        std::cout << "GIBS " << i << " " << layer.date << '\n';
    }
}
void Weather::bind(GLuint program) const {
    constexpr const char* names[] = {"currentMap", "previousMap", "rainMap"};
    for (int i = 0; i < 3; ++i) {
        glActiveTexture(GL_TEXTURE1 + i);
        glBindTexture(GL_TEXTURE_2D, textures[i]);
        glUniform1i(glGetUniformLocation(program, names[i]), i + 1);
    }
    glActiveTexture(GL_TEXTURE0);
    glUniform3i(glGetUniformLocation(program, "weather"), clouds && textures[0], clouds && textures[1],
                rain && textures[2]);
}
} // namespace orbit
