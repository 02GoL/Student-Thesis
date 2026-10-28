#pragma once
#include <volk.h>
#include <stdexcept>
#include <iostream>

class VulkDebug {
    public:
        VulkDebug() = default;
        ~VulkDebug() = default;

        void setupDebugMessenger(VkInstance instance);
        void destroyDebugMessenger(VkInstance instance);

        void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);
        static VkResult setDebugObjectName(VkDevice logicalDevice, VkObjectType type, uint64_t handle, const char* name);

    private:
        VkDebugUtilsMessengerEXT debugMessenger_ = nullptr;

        VkResult createDebugUtilsMessengerEXT(
            VkInstance instance, 
            const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo, 
            const VkAllocationCallbacks* pAllocator, 
            VkDebugUtilsMessengerEXT* pDebugMessenger
        );
        void destroyDebugUtilsMessengerEXT(
            VkInstance instance, 
            VkDebugUtilsMessengerEXT debugMessenger, 
            const VkAllocationCallbacks* pAllocator
        );
        static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
            VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
            VkDebugUtilsMessageTypeFlagsEXT messageType,
            const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
            void* pUserData
        );

};