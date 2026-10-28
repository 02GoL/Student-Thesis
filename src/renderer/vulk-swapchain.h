#include <volk.h>

class VulkSwapchain {
    public:
        VulkSwapchain(VkSurfaceKHR surface) {

        }
        ~VulkSwapchain() {}

    private:
        void createSwapChain() {
            SwapChainSupportDetails swapChainSupport = nonEngine_.querySwapChainSupport(physicalDevice_);

            uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;
            if (swapChainSupport.capabilities.maxImageCount > 0 && 
                imageCount > swapChainSupport.capabilities.maxImageCount) {
                imageCount = swapChainSupport.capabilities.maxImageCount;
            }

            VkPresentModeKHR presentMode = chooseSwapPresentMode(swapChainSupport.presentModes);
            swapchainFormat_ = chooseSwapSurfaceFormat(swapChainSupport.formats);

            VkSwapchainCreateInfoKHR swapchainCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
                .surface = nonEngine_.surface_,
                .minImageCount = imageCount,
                .imageFormat = swapchainFormat_.format,
                .imageColorSpace = swapchainFormat_.colorSpace,
                .imageExtent = { width_, height_ },
                .imageArrayLayers = 1,
                .imageUsage = (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | 
                                                VK_IMAGE_USAGE_TRANSFER_DST_BIT),

                .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
                .queueFamilyIndexCount = 1,
                .pQueueFamilyIndices = &nonEngine_.queueFamily_.graphicsFamily,

                .preTransform = swapChainSupport.capabilities.currentTransform,
                .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
                .presentMode = presentMode
            };
                
            if (vkCreateSwapchainKHR(device_, &swapchainCreateInfo, nullptr, &swapchain_) != VK_SUCCESS) {
                throw std::runtime_error("failed to create swap chain!");
            }
        }

};