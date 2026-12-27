#define VK_USE_PLATFORM_WIN32_KHR
#include <Windows.h>
#include <vulkan/vk_platform.h>
#undef VKAPI_ATTR
#define VKAPI_ATTR __declspec(dllimport)
#include <vulkan/vulkan.h>
#include "triangle_shaders.h"

extern "C" extern const int _fltused = 0;

#pragma function(memset)
extern "C" void* __cdecl memset(void* destination, int value, size_t size)
{
    volatile unsigned char* bytes = static_cast<volatile unsigned char*>(destination);
    while (size--)
        *bytes++ = static_cast<unsigned char>(value);
    return destination;
}

LRESULT CALLBACK window_proc(HWND window_handle, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_DESTROY)
    {
        ExitProcess(0);
    }
    return DefWindowProcW(window_handle, message, wparam, lparam);
}

void maincrt()
{
    // 0
	constexpr int width{1920};
	constexpr int height{1080};

    // 1. Register a Win32 window class so Windows knows how to handle the window.
    HINSTANCE module_handle = GetModuleHandleW(nullptr);
    WNDCLASSW window_class{};
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = module_handle;
    window_class.lpszClassName = L"TinyVulkan";
    RegisterClassW(&window_class);

    // 2. Create a visible 1920x1080 window for Vulkan to draw into.
    constexpr DWORD window_style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE;
    RECT window_rect{ 0, 0, static_cast<LONG>(width), static_cast<LONG>(height) };
    AdjustWindowRect(&window_rect, window_style, FALSE);
    HWND window_handle = CreateWindowExW(0, window_class.lpszClassName, L"TinyVulkan", window_style,
        CW_USEDEFAULT, CW_USEDEFAULT, window_rect.right - window_rect.left,
        window_rect.bottom - window_rect.top, nullptr, nullptr, module_handle, nullptr);

    // 3. Start Vulkan 1.3 and connect it to the Win32 window surface.
    const char* instance_extensions[] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
    VkApplicationInfo application{
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .apiVersion = VK_API_VERSION_1_3
    };
    VkInstanceCreateInfo instance_info{
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &application,
        .enabledExtensionCount = 2,
        .ppEnabledExtensionNames = instance_extensions
    };
    VkInstance instance;
    vkCreateInstance(&instance_info, nullptr, &instance);

    VkWin32SurfaceCreateInfoKHR surface_info{
        .sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,
        .hinstance = module_handle,
        .hwnd = window_handle
    };
    VkSurfaceKHR surface;
    vkCreateWin32SurfaceKHR(instance, &surface_info, nullptr, &surface);

    // 4. Select a physical device, then create its logical device and drawing queue.
    uint32_t device_count = 1;
    VkPhysicalDevice physical_device;
    vkEnumeratePhysicalDevices(instance, &device_count, &physical_device);
    constexpr uint32_t queue_family_index = 0;

    float queue_priority = 1.0f;
    VkDeviceQueueCreateInfo queue_info{
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = queue_family_index,
        .queueCount = 1,
        .pQueuePriorities = &queue_priority
    };
    const char* device_extensions[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    VkPhysicalDeviceDynamicRenderingFeatures dynamic_rendering{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES,
        .dynamicRendering = VK_TRUE
    };
    VkDeviceCreateInfo device_info{
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = &dynamic_rendering,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queue_info,
        .enabledExtensionCount = 1,
        .ppEnabledExtensionNames = device_extensions
    };
    VkDevice device;
    vkCreateDevice(physical_device, &device_info, nullptr, &device);
    VkQueue queue;
    vkGetDeviceQueue(device, queue_family_index, 0, &queue);

    // 5. Choose the render size and create swapchain images for presenting frames.
    VkSurfaceFormatKHR surface_format{ VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR };

    VkExtent2D extent{ width, height };
    VkViewport viewport{ 0.0f, 0.0f, static_cast<float>(extent.width),
        static_cast<float>(extent.height), 0.0f, 1.0f };
    VkRect2D scissor{ { 0, 0 }, extent };
    uint32_t image_count = 2;
    VkSwapchainCreateInfoKHR swapchain_info{
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface = surface,
        .minImageCount = image_count,
        .imageFormat = surface_format.format,
        .imageExtent = extent,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
        .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode = VK_PRESENT_MODE_FIFO_KHR
    };
    VkSwapchainKHR swapchain;
    vkCreateSwapchainKHR(device, &swapchain_info, nullptr, &swapchain);
    VkImage images[8];
    image_count = 8;
    vkGetSwapchainImagesKHR(device, swapchain, &image_count, images);

    // 6. Load the embedded vertex and fragment shader code into Vulkan modules.
    VkShaderModuleCreateInfo shader_info{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = sizeof(vertex_shader),
        .pCode = vertex_shader
    };
    VkShaderModule vertex_module;
    vkCreateShaderModule(device, &shader_info, nullptr, &vertex_module);
    shader_info.codeSize = sizeof(fragment_shader);
    shader_info.pCode = fragment_shader;
    VkShaderModule fragment_module;
    vkCreateShaderModule(device, &shader_info, nullptr, &fragment_module);

    // 7. Describe the shaders and fixed-function settings used to draw a triangle.
    VkPipelineShaderStageCreateInfo shader_stages[2]{
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .module = vertex_module,
            .pName = "main"
        },
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .module = fragment_module,
            .pName = "main"
        }
    };
    VkPipelineVertexInputStateCreateInfo vertex_input{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO
    };
    VkPipelineInputAssemblyStateCreateInfo input_assembly{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST
    };
    VkPipelineViewportStateCreateInfo viewport_state{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .pViewports = &viewport,
        .scissorCount = 1,
        .pScissors = &scissor
    };
    VkPipelineRasterizationStateCreateInfo rasterization{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .lineWidth = 1.0f
    };
    VkPipelineMultisampleStateCreateInfo multisampling{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT
    };
    VkPipelineColorBlendAttachmentState blend_attachment{
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT
    };
    VkPipelineColorBlendStateCreateInfo blending{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = 1,
        .pAttachments = &blend_attachment
    };
    VkPipelineLayoutCreateInfo pipeline_layout_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO
    };
    VkPipelineLayout pipeline_layout;
    vkCreatePipelineLayout(device, &pipeline_layout_info, nullptr, &pipeline_layout);
    VkPipelineRenderingCreateInfo pipeline_rendering{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .colorAttachmentCount = 1,
        .pColorAttachmentFormats = &surface_format.format
    };
    VkGraphicsPipelineCreateInfo pipeline_info{
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &pipeline_rendering,
        .stageCount = 2,
        .pStages = shader_stages,
        .pVertexInputState = &vertex_input,
        .pInputAssemblyState = &input_assembly,
        .pViewportState = &viewport_state,
        .pRasterizationState = &rasterization,
        .pMultisampleState = &multisampling,
        .pColorBlendState = &blending,
        .layout = pipeline_layout
    };
    // 8. Combine those settings into a pipeline that uses dynamic rendering.
    VkPipeline pipeline;
    vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipeline_info, nullptr, &pipeline);

    // 9. Allocate a command buffer and semaphore to coordinate GPU work.
    VkCommandPoolCreateInfo pool_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .queueFamilyIndex = queue_family_index
    };
    VkCommandPool command_pool;
    vkCreateCommandPool(device, &pool_info, nullptr, &command_pool);
    VkCommandBufferAllocateInfo command_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = command_pool,
        .commandBufferCount = 1
    };
    VkCommandBuffer command_buffer;
    vkAllocateCommandBuffers(device, &command_info, &command_buffer);
    VkSemaphoreCreateInfo semaphore_info{
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO
    };
    VkSemaphore image_available;
    vkCreateSemaphore(device, &semaphore_info, nullptr, &image_available);

    // 10. Get an available swapchain image and create a view so Vulkan can render to it.
    uint32_t image_index;
    vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, image_available, VK_NULL_HANDLE, &image_index);
    VkImageViewCreateInfo view_info{
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = images[image_index],
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = surface_format.format,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .levelCount = 1,
            .layerCount = 1
        }
    };
    VkImageView image_view;
    vkCreateImageView(device, &view_info, nullptr, &image_view);

    // 11. Begin recording commands and prepare the image and clear color.
    VkCommandBufferBeginInfo begin_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO
    };
    vkBeginCommandBuffer(command_buffer, &begin_info);
    VkImageMemoryBarrier image_barrier{
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
        .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .image = images[image_index],
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .levelCount = 1,
            .layerCount = 1
        }
    };
    vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, nullptr, 0, nullptr, 1, &image_barrier);
    VkClearValue clear_value{
        .color = { { 0.05f, 0.05f, 0.08f, 1.0f } }
    };
    VkRenderingAttachmentInfo color_attachment{
        .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView = image_view,
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .clearValue = clear_value
    };
    VkRenderingInfo rendering_info{
        .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .renderArea = { .extent = extent },
        .layerCount = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments = &color_attachment
    };

    // 12. Begin dynamic rendering, bind the pipeline, and draw three triangle vertices.
    vkCmdBeginRendering(command_buffer, &rendering_info);
    vkCmdBindPipeline(command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    vkCmdDraw(command_buffer, 3, 1, 0, 0);
    vkCmdEndRendering(command_buffer);
    image_barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    image_barrier.dstAccessMask = 0;
    image_barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    image_barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, 1, &image_barrier);
    vkEndCommandBuffer(command_buffer);

    // 13. Submit the GPU work, then present the completed image to the window.
    VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit_info{
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &image_available,
        .pWaitDstStageMask = &wait_stage,
        .commandBufferCount = 1,
        .pCommandBuffers = &command_buffer
    };
    vkQueueSubmit(queue, 1, &submit_info, VK_NULL_HANDLE);
    VkPresentInfoKHR present_info{
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .swapchainCount = 1,
        .pSwapchains = &swapchain,
        .pImageIndices = &image_index
    };
    vkQueueWaitIdle(queue);
    vkQueuePresentKHR(queue, &present_info);

    // 14. Keep handling Windows messages until the user closes the window.
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0)
    {
        if (message.hwnd)
            window_proc(message.hwnd, message.message, message.wParam, message.lParam);
    }
    ExitProcess(0);
}
