#pragma once

#include <volk.h>
#include <GLFW/glfw3.h>
#include <stdexcept>

class VulkWindow {
    public:
        VulkWindow(uint32_t width, uint32_t height, const char* name) {
            glfwInit();
            glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
            //glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
            window_ = glfwCreateWindow(width, height, name, nullptr, nullptr);
            glfwSetWindowUserPointer(window_, this);
            glfwSetFramebufferSizeCallback(window_, framebufferResizeCallback);

            if(!window_) {
                throw std::runtime_error("failed to create window");
            }
        }

        ~VulkWindow() {
            glfwDestroyWindow(window_);
            glfwTerminate();
        }

        bool shouldClose() { return !window_ || glfwWindowShouldClose(window_); }
        GLFWwindow* getWindow() { return window_; }

    private:
        GLFWwindow* window_ = nullptr;

        bool frameBufferResized = false;

        static void framebufferResizeCallback(GLFWwindow* window, int width, int height) {
            auto app = reinterpret_cast<VulkWindow*>(glfwGetWindowUserPointer(window));
            app->frameBufferResized = true;
        }
};