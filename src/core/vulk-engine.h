#pragma once
#include "vulk-window.h"
#include "vulk-debug.h"

#define GLFW_INCLUDE_VULKAN
#define VOLK_IMPLEMENTATION
#include <volk.h>
#include <GLFW/glfw3.h>
#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>

#include <thread>
#include <iostream>
#include <vector>
#include <set>
#include <string.h>

#ifdef NDEBUG
    constexpr bool enableValidationLayers = false;
#else
    constexpr bool enableValidationLayers = true;
#endif

struct QueueFamilyIndices {
    const static uint32_t INVALID = 0xFFFFFFFF;
    uint32_t graphicsFamily = INVALID;
    uint32_t presentFamily = INVALID;

    VkQueue graphicsQueue = VK_NULL_HANDLE;
    //VkQueue presentQueue = VK_NULL_HANDLE;

    bool isComplete() {
        return graphicsFamily != INVALID && presentFamily != INVALID;
    }
};

struct SwapChainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities;
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> presentModes;
};

class VulkEngine {
    public:
        VulkEngine() {
            try {
                createWindow();
                createInstance();
                createSurface();
                selectPhysicalDevice();
                createDevice();
                createVMA();
            } catch(const std::exception& e) {
                std::cerr << e.what() << std::endl;
            }
        }

        ~VulkEngine() {
            destroyVMA();
            destroyDevice();
            destroySurface();
            destroyInstance();
            destroyWindow();
        }

        void run() {
            while(!vulkWindow_->shouldClose()) {
                glfwPollEvents();
            }
        }

    private:
        uint32_t width_ = 800;
        uint32_t height_ = 600;

        std::unique_ptr<VulkWindow> vulkWindow_ = nullptr;
        VulkDebug vulkDebug_;
        VkInstance instance_ = nullptr;
        VkSurfaceKHR surface_ = nullptr;
        VkPhysicalDevice physicalDevice_ = nullptr;
        VkDevice device_ = nullptr;
        VmaAllocator vmaAllocator_ = nullptr;

        QueueFamilyIndices queueFamily_;

        const std::vector<const char*> validationLayers = {
            "VK_LAYER_KHRONOS_validation"
        };
        const std::vector<const char*> deviceExtensions = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME,
            VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME
        };

        void createWindow() {
            vulkWindow_ = std::make_unique<VulkWindow>(width_, height_, "NonWindow");
        }

        void destroyWindow() {
            if(!vulkWindow_) {
                throw std::runtime_error("Tried destroying window that doesn't exist");
            }
            vulkWindow_ = nullptr;
        }

        void createInstance() {
            if(volkInitialize() != VK_SUCCESS) {
                throw std::runtime_error("failed to create initialize volk");
            }

            if(enableValidationLayers && !checkValidationLayerSupport()) {
                throw std::runtime_error("validation layers requested, but not available");
            }

            VkApplicationInfo appInfo{
                .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                .pApplicationName = "Hello Triangle",
                .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
                .pEngineName = "No Engine",
                .engineVersion = VK_MAKE_VERSION(1, 0, 0),
                .apiVersion = VK_API_VERSION_1_4,
            };

            auto extensions = getRequiredExtensions();
            VkInstanceCreateInfo instanceCreateInfo{
                .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
                .pApplicationInfo = &appInfo,
                .enabledLayerCount = 0,
                .enabledExtensionCount = static_cast<uint32_t>(extensions.size()),
                .ppEnabledExtensionNames = extensions.data()
            };

            if(enableValidationLayers) {
                VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};
                instanceCreateInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
                instanceCreateInfo.ppEnabledLayerNames = validationLayers.data();

                vulkDebug_.populateDebugMessengerCreateInfo(debugCreateInfo);
                instanceCreateInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT*) &debugCreateInfo;
            }

            if(vkCreateInstance(&instanceCreateInfo, nullptr, &instance_) != VK_SUCCESS) {
                throw std::runtime_error("failed to create instance");
            }
            volkLoadInstance(instance_);
        }

        void destroyInstance() {
            if(!instance_) {
                throw std::runtime_error("failed destroying instance that doesn't exist");
            }
            vkDestroyInstance(instance_, nullptr);
            volkFinalize();
            instance_ = nullptr;
        }

        void createSurface() { //might want to make it so window is parameter
            if(glfwCreateWindowSurface(instance_, vulkWindow_->getWindow(), nullptr, &surface_) != VK_SUCCESS) {
                throw std::runtime_error("failed to create window surface!");
            }
        }

        void destroySurface() {
            if(!surface_) {
                throw std::runtime_error("failed destroying surface that doesn't exist");
            }
            vkDestroySurfaceKHR(instance_, surface_, nullptr);
        }

        void selectPhysicalDevice() {
            uint32_t deviceCount = 0;
            vkEnumeratePhysicalDevices(instance_, &deviceCount, nullptr);

            if(deviceCount == 0) {
                throw std::runtime_error("failed to find GPUs with Vulkan support!");
            }

            std::vector<VkPhysicalDevice> devices(deviceCount);
            vkEnumeratePhysicalDevices(instance_, &deviceCount, devices.data());

            for(const auto& device : devices) {
                if(isDeviceSuitable(device)) {
                    physicalDevice_ = device;
                    break;
                }
            }
            VkPhysicalDeviceProperties2 deviceProperties{ 
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 
            };
            vkGetPhysicalDeviceProperties2(physicalDevice_, &deviceProperties);
            std::cout << "Selected device: " << deviceProperties.properties.deviceName <<  "\n";

            if(physicalDevice_ == VK_NULL_HANDLE) {
                throw std::runtime_error("failed to find a suitable GPU!");
            }
        }

        void createDevice() {
            queueFamily_ = findQueueFamilies(physicalDevice_);

            std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
            std::set<uint32_t> uniqueQueueFamilies = {
                queueFamily_.graphicsFamily, 
                queueFamily_.presentFamily
            };

            float queuePriority = 1.0f;
            for (uint32_t queueFamily : uniqueQueueFamilies) {
                VkDeviceQueueCreateInfo queueCreateInfo{
                    .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                    .queueFamilyIndex = queueFamily,
                    .queueCount = 1,
                    .pQueuePriorities = &queuePriority,
                };
                queueCreateInfos.push_back(queueCreateInfo);
            }

            VkPhysicalDeviceVulkan14Features features14 {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
                .pNext = nullptr,
            };
            VkPhysicalDeviceVulkan13Features features13 {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
                .pNext = &features14,
                .synchronization2 = VK_TRUE,
                .dynamicRendering = VK_TRUE,
            };
            VkPhysicalDeviceVulkan12Features features12 {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
                .pNext = &features13,
                .timelineSemaphore = VK_TRUE
            };
            VkPhysicalDeviceFeatures2 deviceFeatures{ 
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, 
                .pNext = &features12 
            };

            VkDeviceCreateInfo createInfo{
                .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                .pNext = &deviceFeatures,
                .queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size()),
                .pQueueCreateInfos = queueCreateInfos.data(),
                .enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size()),
                .ppEnabledExtensionNames = deviceExtensions.data(),
            };

            if (vkCreateDevice(physicalDevice_, &createInfo, nullptr, &device_) != VK_SUCCESS) {
                throw std::runtime_error("failed to create logical device!");
            }
            vkGetDeviceQueue(device_, queueFamily_.graphicsFamily, 0, &queueFamily_.graphicsQueue);
            //vkGetDeviceQueue(device_, queueFamily_.presentFamily, 0, &queueFamily_.presentQueue);
        }

        void destroyDevice() {
            if(!device_) {
                throw std::runtime_error("failed destroying device that doesn't exist");
            }
            vkDestroyDevice(device_, nullptr);
        }

        void createVMA() {
            VmaVulkanFunctions vmaFuncInfo {};
            VmaAllocatorCreateInfo vmaAllocInfo {
                .flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
                .physicalDevice = physicalDevice_,
                .device = device_,
                .pVulkanFunctions = &vmaFuncInfo,
                .instance = instance_,
            };

            vmaImportVulkanFunctionsFromVolk(&vmaAllocInfo, &vmaFuncInfo);

            if (vmaCreateAllocator(&vmaAllocInfo, &vmaAllocator_) != VK_SUCCESS) {
                throw std::runtime_error("failed to initialize vma");
            }
        }

        void destroyVMA() {
            if(!vmaAllocator_) {
                throw std::runtime_error("failed destroying vma allocator that doesn't exist");
            }
            vmaDestroyAllocator(vmaAllocator_);
        }








        bool checkValidationLayerSupport() {
            uint32_t layerCount;
            vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

            std::vector<VkLayerProperties> availableLayers(layerCount);
            vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

            for (const char* layerName : validationLayers) {
                bool layerFound = false;

                for (const auto& layerProperties : availableLayers) {
                    if (strcmp(layerName, layerProperties.layerName) == 0) {
                        layerFound = true;
                        break;
                    }
                }

                if (!layerFound) {
                    return false;
                }
            }

            return true;
        }

        std::vector<const char*> getRequiredExtensions() {
            uint32_t glfwExtensionCount = 0;
            const char** glfwExtensions;
            glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

            std::vector<const char*> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);

            if (enableValidationLayers) {
                extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
            }

            return extensions;
        }

        bool isDeviceSuitable(VkPhysicalDevice physicalDevice) {
            QueueFamilyIndices indices = findQueueFamilies(physicalDevice);
            bool extensionsSupported = checkDeviceExtensionSupport(physicalDevice);

            bool swapChainAdequate = false;
            if (extensionsSupported) {
                SwapChainSupportDetails swapChainSupport = querySwapChainSupport(physicalDevice);
                swapChainAdequate = !swapChainSupport.formats.empty() && !swapChainSupport.presentModes.empty();
            }

            return indices.isComplete() && extensionsSupported && swapChainAdequate;
        }

        QueueFamilyIndices findQueueFamilies(VkPhysicalDevice physicalDevice) {
            QueueFamilyIndices indices;

            uint32_t queueFamilyCount = 0;
            vkGetPhysicalDeviceQueueFamilyProperties2(physicalDevice, &queueFamilyCount, nullptr);

            std::vector<VkQueueFamilyProperties2> queueFamilies(queueFamilyCount, { VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2 });
            vkGetPhysicalDeviceQueueFamilyProperties2(physicalDevice, &queueFamilyCount, queueFamilies.data());

            int i = 0;
            for (const auto& queueFamily : queueFamilies) {
                VkBool32 presentSupport = false;
                vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, i, surface_, &presentSupport);

                if (queueFamily.queueFamilyProperties.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
                    indices.graphicsFamily = i;
                }

                if (presentSupport) {
                    indices.presentFamily = i;
                }

                if (indices.isComplete()) {
                    break;
                }

                i++;
            }
            return indices;
        }

        bool checkDeviceExtensionSupport(VkPhysicalDevice physicalDevice) {
            uint32_t extensionCount;
            vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, nullptr);

            std::vector<VkExtensionProperties> availableExtensions(extensionCount);
            vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, availableExtensions.data());

            std::set<std::string> requiredExtensions(deviceExtensions.begin(), deviceExtensions.end());

            for (const auto& extension : availableExtensions) {
                requiredExtensions.erase(extension.extensionName);
            }

            return requiredExtensions.empty();
        }

        SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice physicalDevice) {
            SwapChainSupportDetails details;
            vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface_, &details.capabilities);

            uint32_t formatCount;
            vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface_, &formatCount, nullptr);

            if (formatCount != 0) {
                details.formats.resize(formatCount);
                vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface_, &formatCount, details.formats.data());
            }
            
            uint32_t presentModeCount;
            vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface_, &presentModeCount, nullptr);

            if (presentModeCount != 0) {
                details.presentModes.resize(presentModeCount);
                vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface_, &presentModeCount, details.presentModes.data());
            }

            return details;
        }

};