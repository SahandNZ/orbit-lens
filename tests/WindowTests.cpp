#include "rendering/Window.hpp"
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <gtest/gtest.h>
#include <array>

TEST(Window, CreatesCoreContextAndRendersToBackBuffer) {
    orbit::Window window(false);
    ASSERT_EQ(glfwGetCurrentContext(), window.native());
    EXPECT_TRUE(GLAD_GL_VERSION_4_1);
    GLint profile{};
    glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
    EXPECT_NE(profile & GL_CONTEXT_CORE_PROFILE_BIT, 0);
    const auto size = window.framebufferSize();
    ASSERT_GT(size.x, 0);
    ASSERT_GT(size.y, 0);
    glClearColor(0.25f, 0.5f, 0.75f, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    std::array<GLubyte, 4> pixel{};
    glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
    EXPECT_NEAR(pixel[0], 64, 1);
    EXPECT_NEAR(pixel[1], 128, 1);
    EXPECT_NEAR(pixel[2], 191, 1);
    EXPECT_FALSE(window.closing());
    glfwSetWindowShouldClose(window.native(), GLFW_TRUE);
    EXPECT_TRUE(window.closing());
}
