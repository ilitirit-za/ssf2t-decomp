/**
 *    Name:        display_vulkan.cpp
 *    Description: the window's display on Vulkan (display_vulkan.h): the game pass with its shaders, the overlay's
 *                 quads, presenting by the mode asked for, and the picture read back for a screenshot
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    A picture is one render pass on the swapchain's image: cleared black, the game pass's quad (shaders/game.frag:
 *    sharp, nearest, scanlines, CRT, from the board's frame uploaded as a texture), then the overlay's quads in the
 *    order they come (shaders/overlay.frag: an image's texel tinted, a white one for a rectangle), blended by alpha.
 *    Two pictures can be in flight. Presenting is mailbox where the device has it (no waiting, no tearing), else
 *    immediate, for low latency; FIFO for vsync. With SSF2T_VULKAN_HEADLESS set the device draws into an image of the
 *    window's size and presents nothing (no surface: the offscreen tests, which read it back).
 *
 *    Vulkan is not linked: its functions are looked up as the display opens (VK_NO_PROTOTYPES, the headers
 *    third_party/vulkan-headers), from the Vulkan library SDL loaded for the window or, without a window's (the
 *    headless tests), the system's own (vulkan-1.dll, libvulkan.so.1); so a machine without Vulkan runs the window
 *    on SDL's renderer rather than not starting at all.
 */
#include "display_vulkan.h"

#define VK_NO_PROTOTYPES
#include <SDL_loadso.h>
#include <SDL_vulkan.h>
#include <vulkan/vulkan.h>

#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

namespace
{

// The Vulkan functions used, but vkCreateInstance (looked up before there is an instance): each a pointer of the
// function's own name, looked up through the instance; the presenting's (surface and swapchain) only with a window
#define VULKAN_FUNCTIONS(X) \
	X(vkAllocateCommandBuffers) \
	X(vkAllocateDescriptorSets) \
	X(vkAllocateMemory) \
	X(vkBeginCommandBuffer) \
	X(vkBindBufferMemory) \
	X(vkBindImageMemory) \
	X(vkCmdBeginRenderPass) \
	X(vkCmdBindDescriptorSets) \
	X(vkCmdBindPipeline) \
	X(vkCmdBindVertexBuffers) \
	X(vkCmdCopyBufferToImage) \
	X(vkCmdCopyImageToBuffer) \
	X(vkCmdDraw) \
	X(vkCmdEndRenderPass) \
	X(vkCmdPipelineBarrier) \
	X(vkCmdPushConstants) \
	X(vkCmdSetScissor) \
	X(vkCmdSetViewport) \
	X(vkCreateBuffer) \
	X(vkCreateCommandPool) \
	X(vkCreateDescriptorPool) \
	X(vkCreateDescriptorSetLayout) \
	X(vkCreateDevice) \
	X(vkCreateFence) \
	X(vkCreateFramebuffer) \
	X(vkCreateGraphicsPipelines) \
	X(vkCreateImage) \
	X(vkCreateImageView) \
	X(vkCreatePipelineLayout) \
	X(vkCreateRenderPass) \
	X(vkCreateSampler) \
	X(vkCreateSemaphore) \
	X(vkCreateShaderModule) \
	X(vkDestroyBuffer) \
	X(vkDestroyCommandPool) \
	X(vkDestroyDescriptorPool) \
	X(vkDestroyDescriptorSetLayout) \
	X(vkDestroyDevice) \
	X(vkDestroyFence) \
	X(vkDestroyFramebuffer) \
	X(vkDestroyImage) \
	X(vkDestroyImageView) \
	X(vkDestroyInstance) \
	X(vkDestroyPipeline) \
	X(vkDestroyPipelineLayout) \
	X(vkDestroyRenderPass) \
	X(vkDestroySampler) \
	X(vkDestroySemaphore) \
	X(vkDestroyShaderModule) \
	X(vkDeviceWaitIdle) \
	X(vkEndCommandBuffer) \
	X(vkEnumerateDeviceExtensionProperties) \
	X(vkEnumeratePhysicalDevices) \
	X(vkFreeCommandBuffers) \
	X(vkFreeDescriptorSets) \
	X(vkFreeMemory) \
	X(vkGetBufferMemoryRequirements) \
	X(vkGetDeviceProcAddr) \
	X(vkGetDeviceQueue) \
	X(vkGetImageMemoryRequirements) \
	X(vkGetPhysicalDeviceMemoryProperties) \
	X(vkGetPhysicalDeviceProperties) \
	X(vkGetPhysicalDeviceQueueFamilyProperties) \
	X(vkMapMemory) \
	X(vkQueueSubmit) \
	X(vkQueueWaitIdle) \
	X(vkResetCommandBuffer) \
	X(vkResetFences) \
	X(vkUpdateDescriptorSets) \
	X(vkWaitForFences)
#define VULKAN_PRESENT_FUNCTIONS(X) \
	X(vkAcquireNextImageKHR) \
	X(vkCreateSwapchainKHR) \
	X(vkDestroySurfaceKHR) \
	X(vkDestroySwapchainKHR) \
	X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
	X(vkGetPhysicalDeviceSurfaceFormatsKHR) \
	X(vkGetPhysicalDeviceSurfacePresentModesKHR) \
	X(vkGetPhysicalDeviceSurfaceSupportKHR) \
	X(vkGetSwapchainImagesKHR) \
	X(vkQueuePresentKHR)

PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
PFN_vkCreateInstance vkCreateInstance;
#define VULKAN_POINTER(name) PFN_##name name;
VULKAN_FUNCTIONS(VULKAN_POINTER)
VULKAN_PRESENT_FUNCTIONS(VULKAN_POINTER)
#undef VULKAN_POINTER
void *own_library;    // (the system's Vulkan library, opened where SDL has not loaded one)

// vkGetInstanceProcAddr: SDL's (from the library it loaded for the window), else the system's library's own
bool find_vulkan()
{
	if (vkGetInstanceProcAddr)
		return true;
	vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)SDL_Vulkan_GetVkGetInstanceProcAddr();
	static const char *const libraries[] = { "vulkan-1.dll", "libvulkan.so.1", "libvulkan.so", "libvulkan.1.dylib",
		"libvulkan.dylib" };
	for (const char *library : libraries)
	{
		if (vkGetInstanceProcAddr)
			break;
		if ((own_library = SDL_LoadObject(library)) != nullptr)
			vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)SDL_LoadFunction(own_library, "vkGetInstanceProcAddr");
	}
	if (vkGetInstanceProcAddr)
		vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkCreateInstance");
	return vkGetInstanceProcAddr && vkCreateInstance;
}

// The rest, through the instance (the presenting's with a window): false (and which is missing said) when one is not
// there
bool find_functions(VkInstance instance, bool presenting)
{
	bool found = true;
#define VULKAN_FIND(name) \
	if ((name = (PFN_##name)vkGetInstanceProcAddr(instance, #name)) == nullptr) \
	{ \
		std::fprintf(stderr, "vulkan: no %s\n", #name); \
		found = false; \
	}
	VULKAN_FUNCTIONS(VULKAN_FIND)
	if (presenting)
	{
		VULKAN_PRESENT_FUNCTIONS(VULKAN_FIND)
	}
#undef VULKAN_FIND
	return found;
}

const uint32_t game_vert[] =
#include "game.vert.inc"
;
const uint32_t game_frag[] =
#include "game.frag.inc"
;
const uint32_t overlay_vert[] =
#include "overlay.vert.inc"
;
const uint32_t overlay_frag[] =
#include "overlay.frag.inc"
;

constexpr int kFrames = 2;                     // pictures in flight
constexpr uint32_t kMaxVertices = 65536;       // the overlay's per picture
constexpr VkFormat kFrameFormat = VK_FORMAT_B8G8R8A8_UNORM;    // the board's 0x00RRGGBB, little endian

struct vertex
{
	float x, y, u, v;
	uint8_t r, g, b, a;
};

struct buffer
{
	VkBuffer handle = VK_NULL_HANDLE;
	VkDeviceMemory memory = VK_NULL_HANDLE;
	void *mapped = nullptr;
	VkDeviceSize size = 0;
};

struct texture
{
	VkImage image = VK_NULL_HANDLE;
	VkDeviceMemory memory = VK_NULL_HANDLE;
	VkImageView view = VK_NULL_HANDLE;
	VkDescriptorSet set = VK_NULL_HANDLE;
	int width = 0, height = 0;
};

struct frame_resources
{
	VkCommandBuffer commands = VK_NULL_HANDLE;
	VkSemaphore acquired = VK_NULL_HANDLE, rendered = VK_NULL_HANDLE;
	VkFence done = VK_NULL_HANDLE;
	buffer upload;          // the board's frame for this picture
	buffer vertices;        // the overlay's quads
	uint32_t vertex_count = 0;
};

struct game_push
{
	float place[4];
	float output_size[2];
	float frame_size[2];
	int32_t mode;
	float time;
};

SDL_Window *window;
bool headless;
VkInstance instance;
VkSurfaceKHR surface;
VkPhysicalDevice physical;
VkDevice device;
uint32_t queue_family;
VkQueue queue;
VkCommandPool pool;
VkDescriptorPool descriptors;
VkDescriptorSetLayout set_layout;
VkSampler nearest_sampler, linear_sampler;
VkRenderPass pass;
VkPipelineLayout game_layout, overlay_layout;
VkPipeline game_pipeline, overlay_pipeline;
VkFormat surface_format = VK_FORMAT_B8G8R8A8_UNORM;

VkSwapchainKHR swapchain;
std::vector<VkImage> images;
std::vector<VkImageView> views;
std::vector<VkFramebuffer> framebuffers;
VkExtent2D extent;
texture headless_target;        // (headless: the picture)

frame_resources frames[kFrames];
int current;
uint32_t image_index;
bool recording, read_already;
texture game_texture;           // the board's frame
texture white;                  // the overlay's rectangles' texel
display_shader shader = DISPLAY_SHARP;
display_present_mode present_mode = DISPLAY_LOW_LATENCY;
bool swapchain_stale;
VkDescriptorSet bound_set;      // the overlay's image bound now
Uint64 started;

// (SSF2T_LATENCY_LOG) each picture's id, the time its inputs were read and it was presented; a thread waits for each to
// be on the screen (vkWaitForPresentKHR) and writes "ID INPUT PRESENT SHOWN" in microseconds from the start
struct timed_present
{
	uint64_t id;
	double input, presented;
};
bool measuring;
FILE *latency_log;
uint64_t present_id;
double input_shown = -1;    // (when the inputs of the frame the next picture shows were read)
std::deque<timed_present> waiting;
std::mutex waiting_lock;
std::condition_variable waiting_signal;
std::thread waiter;
bool waiter_stop;
PFN_vkWaitForPresentKHR wait_for_present;

double microseconds(void)
{
	return double(SDL_GetPerformanceCounter() - started) * 1e6 / double(SDL_GetPerformanceFrequency());
}

void wait_presents(void)
{
	for (;;)
	{
		timed_present next;
		{
			std::unique_lock<std::mutex> hold(waiting_lock);
			waiting_signal.wait(hold, [] { return waiter_stop || !waiting.empty(); });
			if (waiting.empty())
				return;
			next = waiting.front();
			waiting.pop_front();
		}
		if (wait_for_present(device, swapchain, next.id, 2000000000ull) == VK_SUCCESS)
			std::fprintf(latency_log, "%llu %.0f %.0f %.0f\n", (unsigned long long)next.id, next.input, next.presented,
				microseconds());
	}
}

void stop_waiter(void)
{
	if (!waiter.joinable())
		return;
	{
		std::lock_guard<std::mutex> hold(waiting_lock);
		waiter_stop = true;
	}
	waiting_signal.notify_all();
	waiter.join();
	waiter_stop = false;
}

#define CHECK(call) do { VkResult result_ = (call); if (result_ != VK_SUCCESS) { \
	std::fprintf(stderr, "vulkan: %s failed (%d)\n", #call, int(result_)); return false; } } while (0)

uint32_t memory_type(uint32_t bits, VkMemoryPropertyFlags wanted)
{
	VkPhysicalDeviceMemoryProperties properties;
	vkGetPhysicalDeviceMemoryProperties(physical, &properties);
	for (uint32_t index = 0; index < properties.memoryTypeCount; index++)
		if ((bits & (1u << index)) && (properties.memoryTypes[index].propertyFlags & wanted) == wanted)
			return index;
	return UINT32_MAX;
}

bool make_buffer(buffer &into, VkDeviceSize size, VkBufferUsageFlags usage)
{
	VkBufferCreateInfo info = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
	info.size = size;
	info.usage = usage;
	CHECK(vkCreateBuffer(device, &info, nullptr, &into.handle));
	VkMemoryRequirements needs;
	vkGetBufferMemoryRequirements(device, into.handle, &needs);
	VkMemoryAllocateInfo allocate = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
	allocate.allocationSize = needs.size;
	allocate.memoryTypeIndex = memory_type(needs.memoryTypeBits,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
	CHECK(vkAllocateMemory(device, &allocate, nullptr, &into.memory));
	CHECK(vkBindBufferMemory(device, into.handle, into.memory, 0));
	CHECK(vkMapMemory(device, into.memory, 0, size, 0, &into.mapped));
	into.size = size;
	return true;
}

void free_buffer(buffer &which)
{
	if (which.memory)
		vkFreeMemory(device, which.memory, nullptr);
	if (which.handle)
		vkDestroyBuffer(device, which.handle, nullptr);
	which = buffer();
}

VkShaderModule module_of(const uint32_t *code, size_t bytes)
{
	VkShaderModuleCreateInfo info = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
	info.codeSize = bytes;
	info.pCode = code;
	VkShaderModule module = VK_NULL_HANDLE;
	vkCreateShaderModule(device, &info, nullptr, &module);
	return module;
}

// One command buffer run at once, waited for (the textures' uploads and layouts at their making)
template <typename Record> bool run_once(Record record)
{
	VkCommandBufferAllocateInfo allocate = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
	allocate.commandPool = pool;
	allocate.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	allocate.commandBufferCount = 1;
	VkCommandBuffer commands;
	CHECK(vkAllocateCommandBuffers(device, &allocate, &commands));
	VkCommandBufferBeginInfo begin = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
	begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	vkBeginCommandBuffer(commands, &begin);
	record(commands);
	vkEndCommandBuffer(commands);
	VkSubmitInfo submit = { VK_STRUCTURE_TYPE_SUBMIT_INFO };
	submit.commandBufferCount = 1;
	submit.pCommandBuffers = &commands;
	vkQueueSubmit(queue, 1, &submit, VK_NULL_HANDLE);
	vkQueueWaitIdle(queue);
	vkFreeCommandBuffers(device, pool, 1, &commands);
	return true;
}

void barrier(VkCommandBuffer commands, VkImage image, VkImageLayout from, VkImageLayout to, VkAccessFlags source_access,
	VkAccessFlags target_access, VkPipelineStageFlags source_stage, VkPipelineStageFlags target_stage)
{
	VkImageMemoryBarrier info = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
	info.oldLayout = from;
	info.newLayout = to;
	info.srcAccessMask = source_access;
	info.dstAccessMask = target_access;
	info.srcQueueFamilyIndex = info.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	info.image = image;
	info.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
	vkCmdPipelineBarrier(commands, source_stage, target_stage, 0, 0, nullptr, 0, nullptr, 1, &info);
}

bool make_image(texture &into, int width, int height, VkFormat format, VkImageUsageFlags usage)
{
	VkImageCreateInfo info = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
	info.imageType = VK_IMAGE_TYPE_2D;
	info.format = format;
	info.extent = { uint32_t(width), uint32_t(height), 1 };
	info.mipLevels = info.arrayLayers = 1;
	info.samples = VK_SAMPLE_COUNT_1_BIT;
	info.tiling = VK_IMAGE_TILING_OPTIMAL;
	info.usage = usage;
	info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	CHECK(vkCreateImage(device, &info, nullptr, &into.image));
	VkMemoryRequirements needs;
	vkGetImageMemoryRequirements(device, into.image, &needs);
	VkMemoryAllocateInfo allocate = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
	allocate.allocationSize = needs.size;
	allocate.memoryTypeIndex = memory_type(needs.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
	CHECK(vkAllocateMemory(device, &allocate, nullptr, &into.memory));
	CHECK(vkBindImageMemory(device, into.image, into.memory, 0));
	VkImageViewCreateInfo view = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
	view.image = into.image;
	view.viewType = VK_IMAGE_VIEW_TYPE_2D;
	view.format = format;
	view.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
	CHECK(vkCreateImageView(device, &view, nullptr, &into.view));
	into.width = width;
	into.height = height;
	return true;
}

void free_image(texture &which)
{
	if (which.set)
		vkFreeDescriptorSets(device, descriptors, 1, &which.set);
	if (which.view)
		vkDestroyImageView(device, which.view, nullptr);
	if (which.image)
		vkDestroyImage(device, which.image, nullptr);
	if (which.memory)
		vkFreeMemory(device, which.memory, nullptr);
	which = texture();
}

bool describe(texture &which, VkSampler sampler)
{
	VkDescriptorSetAllocateInfo allocate = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
	allocate.descriptorPool = descriptors;
	allocate.descriptorSetCount = 1;
	allocate.pSetLayouts = &set_layout;
	CHECK(vkAllocateDescriptorSets(device, &allocate, &which.set));
	VkDescriptorImageInfo image = { sampler, which.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
	VkWriteDescriptorSet write = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
	write.dstSet = which.set;
	write.descriptorCount = 1;
	write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	write.pImageInfo = &image;
	vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
	return true;
}

// A sampled texture of these pixels (B8G8R8A8, rows of 'pitch' bytes), uploaded once
bool make_texture(texture &into, const uint32_t *pixels, int width, int height, int pitch, VkSampler sampler)
{
	if (!make_image(into, width, height, kFrameFormat, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT))
		return false;
	buffer staging;
	if (!make_buffer(staging, VkDeviceSize(width) * height * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT))
		return false;
	for (int y = 0; y < height; y++)
		std::memcpy((uint8_t *)staging.mapped + size_t(y) * width * 4, (const uint8_t *)pixels + size_t(y) * pitch,
			size_t(width) * 4);
	run_once([&](VkCommandBuffer commands) {
		barrier(commands, into.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0,
			VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
		VkBufferImageCopy copy = {};
		copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
		copy.imageExtent = { uint32_t(width), uint32_t(height), 1 };
		vkCmdCopyBufferToImage(commands, staging.handle, into.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
		barrier(commands, into.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
			VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
			VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
	});
	free_buffer(staging);
	return describe(into, sampler);
}

bool make_device(void)
{
	uint32_t count = 0;
	vkEnumeratePhysicalDevices(instance, &count, nullptr);
	std::vector<VkPhysicalDevice> found(count);
	vkEnumeratePhysicalDevices(instance, &count, found.data());
	// (a discrete GPU first, then any, with a queue that draws and presents)
	for (int pass_ = 0; pass_ < 2 && !physical; pass_++)
		for (VkPhysicalDevice candidate : found)
		{
			VkPhysicalDeviceProperties properties;
			vkGetPhysicalDeviceProperties(candidate, &properties);
			if (pass_ == 0 && properties.deviceType != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
				continue;
			uint32_t families = 0;
			vkGetPhysicalDeviceQueueFamilyProperties(candidate, &families, nullptr);
			std::vector<VkQueueFamilyProperties> family(families);
			vkGetPhysicalDeviceQueueFamilyProperties(candidate, &families, family.data());
			for (uint32_t index = 0; index < families; index++)
			{
				VkBool32 presents = VK_TRUE;
				if (!headless)
					vkGetPhysicalDeviceSurfaceSupportKHR(candidate, index, surface, &presents);
				if ((family[index].queueFlags & VK_QUEUE_GRAPHICS_BIT) && presents)
				{
					physical = candidate;
					queue_family = index;
					break;
				}
			}
			if (physical)
				break;
		}
	if (!physical)
	{
		std::fprintf(stderr, "vulkan: no device that draws and presents\n");
		return false;
	}
	const float priority = 1.0f;
	VkDeviceQueueCreateInfo queue_info = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
	queue_info.queueFamilyIndex = queue_family;
	queue_info.queueCount = 1;
	queue_info.pQueuePriorities = &priority;
	const char *extensions[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME, "VK_KHR_present_id", "VK_KHR_present_wait" };
	VkDeviceCreateInfo info = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
	info.queueCreateInfoCount = 1;
	info.pQueueCreateInfos = &queue_info;
	info.enabledExtensionCount = headless ? 0 : 1;
	info.ppEnabledExtensionNames = extensions;
	// (the latency's measurement: present ids and waiting for them, where the device has both)
	VkPhysicalDevicePresentIdFeaturesKHR present_id_features = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR };
	VkPhysicalDevicePresentWaitFeaturesKHR present_wait_features = {
		VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_FEATURES_KHR };
	if (measuring && !headless)
	{
		uint32_t count = 0;
		vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
		std::vector<VkExtensionProperties> offered(count);
		vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, offered.data());
		int found = 0;
		for (const VkExtensionProperties &each : offered)
			found += !std::strcmp(each.extensionName, "VK_KHR_present_id")
				|| !std::strcmp(each.extensionName, "VK_KHR_present_wait");
		if (found == 2)
		{
			present_id_features.presentId = VK_TRUE;
			present_wait_features.presentWait = VK_TRUE;
			present_id_features.pNext = &present_wait_features;
			info.pNext = &present_id_features;
			info.enabledExtensionCount = 3;
		}
		else
			measuring = false;
	}
	CHECK(vkCreateDevice(physical, &info, nullptr, &device));
	vkGetDeviceQueue(device, queue_family, 0, &queue);
	if (measuring)
		wait_for_present = (PFN_vkWaitForPresentKHR)vkGetDeviceProcAddr(device, "vkWaitForPresentKHR");
	measuring = measuring && wait_for_present;
	VkCommandPoolCreateInfo pool_info = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
	pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
	pool_info.queueFamilyIndex = queue_family;
	CHECK(vkCreateCommandPool(device, &pool_info, nullptr, &pool));
	return true;
}

bool make_pipelines(void)
{
	VkDescriptorPoolSize size = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 64 };
	VkDescriptorPoolCreateInfo pool_info = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
	pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
	pool_info.maxSets = 64;
	pool_info.poolSizeCount = 1;
	pool_info.pPoolSizes = &size;
	CHECK(vkCreateDescriptorPool(device, &pool_info, nullptr, &descriptors));
	VkDescriptorSetLayoutBinding binding = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT };
	VkDescriptorSetLayoutCreateInfo layout_info = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
	layout_info.bindingCount = 1;
	layout_info.pBindings = &binding;
	CHECK(vkCreateDescriptorSetLayout(device, &layout_info, nullptr, &set_layout));
	VkSamplerCreateInfo sampler = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
	sampler.magFilter = sampler.minFilter = VK_FILTER_NEAREST;
	sampler.addressModeU = sampler.addressModeV = sampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	CHECK(vkCreateSampler(device, &sampler, nullptr, &nearest_sampler));
	sampler.magFilter = sampler.minFilter = VK_FILTER_LINEAR;
	CHECK(vkCreateSampler(device, &sampler, nullptr, &linear_sampler));

	VkAttachmentDescription attachment = {};
	attachment.format = headless ? kFrameFormat : surface_format;
	attachment.samples = VK_SAMPLE_COUNT_1_BIT;
	attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	attachment.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;    // (read back or presented after, see finish)
	VkAttachmentReference reference = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
	VkSubpassDescription subpass = {};
	subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpass.colorAttachmentCount = 1;
	subpass.pColorAttachments = &reference;
	VkSubpassDependency dependency = {};
	dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
	dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	VkRenderPassCreateInfo pass_info = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO };
	pass_info.attachmentCount = 1;
	pass_info.pAttachments = &attachment;
	pass_info.subpassCount = 1;
	pass_info.pSubpasses = &subpass;
	pass_info.dependencyCount = 1;
	pass_info.pDependencies = &dependency;
	CHECK(vkCreateRenderPass(device, &pass_info, nullptr, &pass));

	VkPushConstantRange game_range = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(game_push) };
	VkPipelineLayoutCreateInfo layout = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
	layout.setLayoutCount = 1;
	layout.pSetLayouts = &set_layout;
	layout.pushConstantRangeCount = 1;
	layout.pPushConstantRanges = &game_range;
	CHECK(vkCreatePipelineLayout(device, &layout, nullptr, &game_layout));
	VkPushConstantRange overlay_range = { VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(float) * 2 };
	layout.pPushConstantRanges = &overlay_range;
	CHECK(vkCreatePipelineLayout(device, &layout, nullptr, &overlay_layout));

	for (int which = 0; which < 2; which++)
	{
		const bool game = which == 0;
		VkShaderModule vert = game ? module_of(game_vert, sizeof(game_vert)) : module_of(overlay_vert, sizeof(overlay_vert));
		VkShaderModule frag = game ? module_of(game_frag, sizeof(game_frag)) : module_of(overlay_frag, sizeof(overlay_frag));
		VkPipelineShaderStageCreateInfo stages[2] = {
			{ VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, vert, "main" },
			{ VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, frag, "main" },
		};
		VkVertexInputBindingDescription vertex_binding = { 0, sizeof(vertex), VK_VERTEX_INPUT_RATE_VERTEX };
		VkVertexInputAttributeDescription attributes[3] = {
			{ 0, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(vertex, x) },
			{ 1, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(vertex, u) },
			{ 2, 0, VK_FORMAT_R8G8B8A8_UNORM, offsetof(vertex, r) },
		};
		VkPipelineVertexInputStateCreateInfo input = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
		if (!game)
		{
			input.vertexBindingDescriptionCount = 1;
			input.pVertexBindingDescriptions = &vertex_binding;
			input.vertexAttributeDescriptionCount = 3;
			input.pVertexAttributeDescriptions = attributes;
		}
		VkPipelineInputAssemblyStateCreateInfo assembly = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
		assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		VkPipelineViewportStateCreateInfo viewport = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
		viewport.viewportCount = viewport.scissorCount = 1;
		VkPipelineRasterizationStateCreateInfo raster = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
		raster.polygonMode = VK_POLYGON_MODE_FILL;
		raster.cullMode = VK_CULL_MODE_NONE;
		raster.lineWidth = 1.0f;
		VkPipelineMultisampleStateCreateInfo multisample = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
		multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
		VkPipelineColorBlendAttachmentState blend = {};
		blend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT
			| VK_COLOR_COMPONENT_A_BIT;
		if (!game)
		{
			blend.blendEnable = VK_TRUE;
			blend.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
			blend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
			blend.colorBlendOp = VK_BLEND_OP_ADD;
			blend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
			blend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
			blend.alphaBlendOp = VK_BLEND_OP_ADD;
		}
		VkPipelineColorBlendStateCreateInfo blending = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
		blending.attachmentCount = 1;
		blending.pAttachments = &blend;
		VkDynamicState dynamic_states[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
		VkPipelineDynamicStateCreateInfo dynamic = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
		dynamic.dynamicStateCount = 2;
		dynamic.pDynamicStates = dynamic_states;
		VkGraphicsPipelineCreateInfo info = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
		info.stageCount = 2;
		info.pStages = stages;
		info.pVertexInputState = &input;
		info.pInputAssemblyState = &assembly;
		info.pViewportState = &viewport;
		info.pRasterizationState = &raster;
		info.pMultisampleState = &multisample;
		info.pColorBlendState = &blending;
		info.pDynamicState = &dynamic;
		info.layout = game ? game_layout : overlay_layout;
		info.renderPass = pass;
		VkResult made = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &info, nullptr,
			game ? &game_pipeline : &overlay_pipeline);
		vkDestroyShaderModule(device, vert, nullptr);
		vkDestroyShaderModule(device, frag, nullptr);
		if (made != VK_SUCCESS)
			return false;
	}
	return true;
}

VkPresentModeKHR chosen_present_mode(void)
{
	uint32_t count = 0;
	vkGetPhysicalDeviceSurfacePresentModesKHR(physical, surface, &count, nullptr);
	std::vector<VkPresentModeKHR> modes(count);
	vkGetPhysicalDeviceSurfacePresentModesKHR(physical, surface, &count, modes.data());
	auto has = [&](VkPresentModeKHR mode) {
		for (VkPresentModeKHR each : modes)
			if (each == mode)
				return true;
		return false;
	};
	if (present_mode == DISPLAY_LOW_LATENCY)
	{
		if (has(VK_PRESENT_MODE_MAILBOX_KHR))
			return VK_PRESENT_MODE_MAILBOX_KHR;
		if (has(VK_PRESENT_MODE_IMMEDIATE_KHR))
			return VK_PRESENT_MODE_IMMEDIATE_KHR;
	}
	return VK_PRESENT_MODE_FIFO_KHR;
}

void free_swapchain(void)
{
	for (VkFramebuffer each : framebuffers)
		vkDestroyFramebuffer(device, each, nullptr);
	for (VkImageView each : views)
		vkDestroyImageView(device, each, nullptr);
	framebuffers.clear();
	views.clear();
	images.clear();
	if (swapchain)
		vkDestroySwapchainKHR(device, swapchain, nullptr);
	swapchain = VK_NULL_HANDLE;
	free_image(headless_target);
}

bool make_framebuffer(VkImageView view, VkFramebuffer *into)
{
	VkFramebufferCreateInfo info = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO };
	info.renderPass = pass;
	info.attachmentCount = 1;
	info.pAttachments = &view;
	info.width = extent.width;
	info.height = extent.height;
	info.layers = 1;
	CHECK(vkCreateFramebuffer(device, &info, nullptr, into));
	return true;
}

bool make_swapchain(void)
{
	int width = 0, height = 0;
	if (headless)
		SDL_GetWindowSize(window, &width, &height);
	else
		SDL_Vulkan_GetDrawableSize(window, &width, &height);
	if (headless)
	{
		extent = { uint32_t(SDL_max(width, 1)), uint32_t(SDL_max(height, 1)) };
		if (!make_image(headless_target, int(extent.width), int(extent.height), kFrameFormat,
				VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT))
			return false;
		images.push_back(headless_target.image);
		views.push_back(VK_NULL_HANDLE);
		framebuffers.resize(1);
		return make_framebuffer(headless_target.view, &framebuffers[0]);
	}
	VkSurfaceCapabilitiesKHR capabilities;
	vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical, surface, &capabilities);
	extent = capabilities.currentExtent.width != UINT32_MAX ? capabilities.currentExtent
		: VkExtent2D{ uint32_t(width), uint32_t(height) };
	if (extent.width == 0 || extent.height == 0)
		return false;
	uint32_t count = capabilities.minImageCount + 1;
	if (capabilities.maxImageCount && count > capabilities.maxImageCount)
		count = capabilities.maxImageCount;
	VkSwapchainCreateInfoKHR info = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
	info.surface = surface;
	info.minImageCount = count;
	info.imageFormat = surface_format;
	info.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
	info.imageExtent = extent;
	info.imageArrayLayers = 1;
	info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
	info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
	info.preTransform = capabilities.currentTransform;
	info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	info.presentMode = chosen_present_mode();
	info.clipped = VK_TRUE;
	CHECK(vkCreateSwapchainKHR(device, &info, nullptr, &swapchain));
	vkGetSwapchainImagesKHR(device, swapchain, &count, nullptr);
	images.resize(count);
	vkGetSwapchainImagesKHR(device, swapchain, &count, images.data());
	views.resize(count);
	framebuffers.resize(count);
	for (uint32_t index = 0; index < count; index++)
	{
		VkImageViewCreateInfo view = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
		view.image = images[index];
		view.viewType = VK_IMAGE_VIEW_TYPE_2D;
		view.format = surface_format;
		view.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		CHECK(vkCreateImageView(device, &view, nullptr, &views[index]));
		if (!make_framebuffer(views[index], &framebuffers[index]))
			return false;
	}
	swapchain_stale = false;
	return true;
}

bool remake_swapchain(void)
{
	stop_waiter();    // (its waits are on the old swapchain's ids)
	vkDeviceWaitIdle(device);
	free_swapchain();
	return make_swapchain();
}

// The picture begun: its image acquired, its commands begun, the render pass cleared (once a picture)
bool begin(void)
{
	if (recording)
		return true;
	frame_resources &frame = frames[current];
	vkWaitForFences(device, 1, &frame.done, VK_TRUE, UINT64_MAX);
	int width = 0, height = 0;
	vulkan_output_size(&width, &height);
	if (width <= 0 || height <= 0)
		return false;    // (minimised: nothing to draw into)
	// (a window resized or maximised: Wayland does not say the swapchain is out of date, so its size is compared here,
	// and the picture's place, worked out for the window's size, is drawn into an image of that size)
	if (swapchain_stale || uint32_t(width) != extent.width || uint32_t(height) != extent.height)
		if (!remake_swapchain())
			return false;
	if (headless)
		image_index = 0;
	else
	{
		VkResult got = vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, frame.acquired, VK_NULL_HANDLE, &image_index);
		if (got == VK_ERROR_OUT_OF_DATE_KHR)
		{
			if (!remake_swapchain())
				return false;
			got = vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, frame.acquired, VK_NULL_HANDLE, &image_index);
		}
		if (got != VK_SUCCESS && got != VK_SUBOPTIMAL_KHR)
			return false;
	}
	vkResetFences(device, 1, &frame.done);
	vkResetCommandBuffer(frame.commands, 0);
	VkCommandBufferBeginInfo info = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
	info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	vkBeginCommandBuffer(frame.commands, &info);
	frame.vertex_count = 0;
	recording = true;
	read_already = false;
	bound_set = VK_NULL_HANDLE;
	return true;
}

void begin_pass(void)
{
	frame_resources &frame = frames[current];
	VkClearValue clear = {};
	clear.color = { { 0.0f, 0.0f, 0.0f, 1.0f } };
	VkRenderPassBeginInfo info = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO };
	info.renderPass = pass;
	info.framebuffer = framebuffers[image_index];
	info.renderArea.extent = extent;
	info.clearValueCount = 1;
	info.pClearValues = &clear;
	vkCmdBeginRenderPass(frame.commands, &info, VK_SUBPASS_CONTENTS_INLINE);
	VkViewport viewport = { 0, 0, float(extent.width), float(extent.height), 0, 1 };
	VkRect2D scissor = { { 0, 0 }, extent };
	vkCmdSetViewport(frame.commands, 0, 1, &viewport);
	vkCmdSetScissor(frame.commands, 0, 1, &scissor);
}

bool in_pass;

void ensure_pass(void)
{
	if (!begin())
		return;
	if (!in_pass)
	{
		begin_pass();
		in_pass = true;
	}
}

// The picture's commands ended and submitted (to be presented, or read back first)
bool finish(buffer *read_into)
{
	frame_resources &frame = frames[current];
	if (!recording)
		return false;
	ensure_pass();
	vkCmdEndRenderPass(frame.commands);
	in_pass = false;
	VkImage image = images[image_index];
	if (read_into)
	{
		VkBufferImageCopy copy = {};
		copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
		copy.imageExtent = { extent.width, extent.height, 1 };
		vkCmdCopyImageToBuffer(frame.commands, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, read_into->handle, 1, &copy);
	}
	if (!headless)
		barrier(frame.commands, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
			VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_TRANSFER_READ_BIT, 0,
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
			VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
	vkEndCommandBuffer(frame.commands);
	VkPipelineStageFlags wait = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	VkSubmitInfo submit = { VK_STRUCTURE_TYPE_SUBMIT_INFO };
	if (!headless)
	{
		submit.waitSemaphoreCount = 1;
		submit.pWaitSemaphores = &frame.acquired;
		submit.pWaitDstStageMask = &wait;
		submit.signalSemaphoreCount = 1;
		submit.pSignalSemaphores = &frame.rendered;
	}
	submit.commandBufferCount = 1;
	submit.pCommandBuffers = &frame.commands;
	vkQueueSubmit(queue, 1, &submit, frame.done);
	recording = false;
	return true;
}

void quad(SDL_Rect to, float u0, float v0, float u1, float v1, SDL_Color tint)
{
	frame_resources &frame = frames[current];
	if (frame.vertex_count + 6 > kMaxVertices)
		return;
	vertex *at = (vertex *)frame.vertices.mapped + frame.vertex_count;
	const float x0 = float(to.x), y0 = float(to.y), x1 = float(to.x + to.w), y1 = float(to.y + to.h);
	const vertex corners[6] = {
		{ x0, y0, u0, v0, tint.r, tint.g, tint.b, tint.a }, { x1, y0, u1, v0, tint.r, tint.g, tint.b, tint.a },
		{ x0, y1, u0, v1, tint.r, tint.g, tint.b, tint.a }, { x1, y0, u1, v0, tint.r, tint.g, tint.b, tint.a },
		{ x1, y1, u1, v1, tint.r, tint.g, tint.b, tint.a }, { x0, y1, u0, v1, tint.r, tint.g, tint.b, tint.a },
	};
	std::memcpy(at, corners, sizeof(corners));
	vkCmdDraw(frame.commands, 6, 1, frame.vertex_count, 0);
	frame.vertex_count += 6;
}

void use_overlay(VkDescriptorSet set)
{
	frame_resources &frame = frames[current];
	ensure_pass();
	if (bound_set == VK_NULL_HANDLE)
	{
		vkCmdBindPipeline(frame.commands, VK_PIPELINE_BIND_POINT_GRAPHICS, overlay_pipeline);
		const float size[2] = { float(extent.width), float(extent.height) };
		vkCmdPushConstants(frame.commands, overlay_layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(size), size);
		VkDeviceSize offset = 0;
		vkCmdBindVertexBuffers(frame.commands, 0, 1, &frame.vertices.handle, &offset);
	}
	if (set != bound_set)
	{
		vkCmdBindDescriptorSets(frame.commands, VK_PIPELINE_BIND_POINT_GRAPHICS, overlay_layout, 0, 1, &set, 0, nullptr);
		bound_set = set;
	}
}

bool open_device(void)
{
	unsigned count = 0;
	if (!find_vulkan())
	{
		std::fprintf(stderr, "vulkan: no Vulkan library\n");
		return false;
	}
	std::vector<const char *> extensions;
	if (!headless)
	{
		if (!SDL_Vulkan_GetInstanceExtensions(window, &count, nullptr))
			return false;
		extensions.resize(count);
		SDL_Vulkan_GetInstanceExtensions(window, &count, extensions.data());
	}
	VkApplicationInfo application = { VK_STRUCTURE_TYPE_APPLICATION_INFO };
	application.pApplicationName = "Super Street Fighter II Turbo";
	application.apiVersion = VK_API_VERSION_1_0;
	VkInstanceCreateInfo info = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
	info.pApplicationInfo = &application;
	info.enabledExtensionCount = uint32_t(extensions.size());
	info.ppEnabledExtensionNames = extensions.data();
	CHECK(vkCreateInstance(&info, nullptr, &instance));
	if (!find_functions(instance, !headless))
		return false;
	if (!headless && !SDL_Vulkan_CreateSurface(window, instance, &surface))
	{
		std::fprintf(stderr, "vulkan: no surface: %s\n", SDL_GetError());
		return false;
	}
	if (!make_device())
		return false;
	if (!headless)
	{
		uint32_t formats = 0;
		vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &formats, nullptr);
		std::vector<VkSurfaceFormatKHR> format(formats);
		vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &formats, format.data());
		surface_format = format.empty() ? VK_FORMAT_B8G8R8A8_UNORM : format[0].format;
		for (const VkSurfaceFormatKHR &each : format)
			if (each.format == VK_FORMAT_B8G8R8A8_UNORM)
				surface_format = each.format;    // (unorm, as SDL's renderer writes the frame's values)
	}
	if (!make_pipelines() || !make_swapchain())
		return false;
	for (frame_resources &frame : frames)
	{
		VkCommandBufferAllocateInfo allocate = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
		allocate.commandPool = pool;
		allocate.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocate.commandBufferCount = 1;
		CHECK(vkAllocateCommandBuffers(device, &allocate, &frame.commands));
		VkSemaphoreCreateInfo semaphore = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
		CHECK(vkCreateSemaphore(device, &semaphore, nullptr, &frame.acquired));
		CHECK(vkCreateSemaphore(device, &semaphore, nullptr, &frame.rendered));
		VkFenceCreateInfo fence = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
		fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
		CHECK(vkCreateFence(device, &fence, nullptr, &frame.done));
		if (!make_buffer(frame.vertices, kMaxVertices * sizeof(vertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT))
			return false;
	}
	const uint32_t one = 0xFFFFFFFFu;
	return make_texture(white, &one, 1, 1, 4, nearest_sampler);
}

} // namespace

bool vulkan_available(void)
{
	static int known = -1;
	if (known < 0)
		known = (getenv("SSF2T_VULKAN_HEADLESS") || SDL_Vulkan_LoadLibrary(nullptr) == 0) && find_vulkan();
	return known == 1;
}

bool vulkan_open(SDL_Window *on)
{
	window = on;
	headless = getenv("SSF2T_VULKAN_HEADLESS") != nullptr;
	started = SDL_GetPerformanceCounter();
	const char *log = getenv("SSF2T_LATENCY_LOG");
	measuring = log && !headless && (latency_log = std::fopen(log, "w")) != nullptr;
	if (open_device())
		return true;
	vulkan_close();
	return false;
}

void vulkan_close(void)
{
	if (!instance)
		return;
	stop_waiter();
	if (latency_log)
		std::fclose(latency_log);
	latency_log = nullptr;
	if (device)
	{
		vkDeviceWaitIdle(device);
		free_image(game_texture);
		free_image(white);
		for (frame_resources &frame : frames)
		{
			free_buffer(frame.upload);
			free_buffer(frame.vertices);
			if (frame.done)
				vkDestroyFence(device, frame.done, nullptr);
			if (frame.acquired)
				vkDestroySemaphore(device, frame.acquired, nullptr);
			if (frame.rendered)
				vkDestroySemaphore(device, frame.rendered, nullptr);
			frame = frame_resources();
		}
		free_swapchain();
		if (game_pipeline)
			vkDestroyPipeline(device, game_pipeline, nullptr);
		if (overlay_pipeline)
			vkDestroyPipeline(device, overlay_pipeline, nullptr);
		if (game_layout)
			vkDestroyPipelineLayout(device, game_layout, nullptr);
		if (overlay_layout)
			vkDestroyPipelineLayout(device, overlay_layout, nullptr);
		if (pass)
			vkDestroyRenderPass(device, pass, nullptr);
		if (nearest_sampler)
			vkDestroySampler(device, nearest_sampler, nullptr);
		if (linear_sampler)
			vkDestroySampler(device, linear_sampler, nullptr);
		if (set_layout)
			vkDestroyDescriptorSetLayout(device, set_layout, nullptr);
		if (descriptors)
			vkDestroyDescriptorPool(device, descriptors, nullptr);
		if (pool)
			vkDestroyCommandPool(device, pool, nullptr);
		vkDestroyDevice(device, nullptr);
	}
	if (surface && vkDestroySurfaceKHR)
		vkDestroySurfaceKHR(instance, surface, nullptr);
	if (vkDestroyInstance)    /* (not found: the instance's functions were not all there) */
		vkDestroyInstance(instance, nullptr);
	instance = VK_NULL_HANDLE;
	device = VK_NULL_HANDLE;
	surface = VK_NULL_HANDLE;
	physical = VK_NULL_HANDLE;
	game_pipeline = overlay_pipeline = VK_NULL_HANDLE;
	game_layout = overlay_layout = VK_NULL_HANDLE;
	pass = VK_NULL_HANDLE;
	nearest_sampler = linear_sampler = VK_NULL_HANDLE;
	set_layout = VK_NULL_HANDLE;
	descriptors = VK_NULL_HANDLE;
	pool = VK_NULL_HANDLE;
	recording = in_pass = false;
}

void vulkan_settings(display_shader which, display_present_mode mode)
{
	shader = which;
	if (mode != present_mode)
	{
		present_mode = mode;
		swapchain_stale = true;    // (the present mode is the swapchain's)
	}
}

void vulkan_output_size(int *width, int *height)
{
	if (headless)
	{
		SDL_GetWindowSize(window, width, height);
		return;
	}
	SDL_Vulkan_GetDrawableSize(window, width, height);
}

void vulkan_game(const uint32_t *pixels, int width, int height, SDL_Rect place)
{
	if (!begin())
		return;
	frame_resources &frame = frames[current];
	const VkDeviceSize bytes = VkDeviceSize(width) * height * 4;
	if (game_texture.width != width || game_texture.height != height)
	{
		vkDeviceWaitIdle(device);
		free_image(game_texture);
		for (frame_resources &each : frames)
			free_buffer(each.upload);
		if (!make_texture(game_texture, pixels, width, height, width * 4, nearest_sampler))
			return;
	}
	if (!frame.upload.handle && !make_buffer(frame.upload, bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT))
		return;
	std::memcpy(frame.upload.mapped, pixels, size_t(bytes));
	// (the frame's upload before the render pass)
	if (in_pass)
	{
		vkCmdEndRenderPass(frame.commands);
		in_pass = false;
	}
	barrier(frame.commands, game_texture.image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
		VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
		VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
	VkBufferImageCopy copy = {};
	copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
	copy.imageExtent = { uint32_t(width), uint32_t(height), 1 };
	vkCmdCopyBufferToImage(frame.commands, frame.upload.handle, game_texture.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
		1, &copy);
	barrier(frame.commands, game_texture.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
		VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
		VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
	ensure_pass();
	game_push push = {};
	push.place[0] = float(place.x);
	push.place[1] = float(place.y);
	push.place[2] = float(place.w);
	push.place[3] = float(place.h);
	push.output_size[0] = float(extent.width);
	push.output_size[1] = float(extent.height);
	push.frame_size[0] = float(width);
	push.frame_size[1] = float(height);
	push.mode = int32_t(shader);
	push.time = float(double(SDL_GetPerformanceCounter() - started) / double(SDL_GetPerformanceFrequency()));
	vkCmdBindPipeline(frame.commands, VK_PIPELINE_BIND_POINT_GRAPHICS, game_pipeline);
	vkCmdBindDescriptorSets(frame.commands, VK_PIPELINE_BIND_POINT_GRAPHICS, game_layout, 0, 1, &game_texture.set, 0,
		nullptr);
	vkCmdPushConstants(frame.commands, game_layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
		sizeof(push), &push);
	vkCmdDraw(frame.commands, 6, 1, 0, 0);
	bound_set = VK_NULL_HANDLE;    // (the overlay binds its pipeline again)
}

void vulkan_fill(SDL_Rect rect, SDL_Color colour)
{
	use_overlay(white.set);
	if (recording)
		quad(rect, 0.5f, 0.5f, 0.5f, 0.5f, colour);
}

struct vulkan_image
{
	texture image;
};

struct vulkan_image *vulkan_image_create(const uint32_t *pixels, int width, int height, int pitch)
{
	vulkan_image *image = new vulkan_image();
	if (!make_texture(image->image, pixels, width, height, pitch, nearest_sampler))
	{
		free_image(image->image);
		delete image;
		return nullptr;
	}
	return image;
}

void vulkan_image_destroy(struct vulkan_image *image)
{
	if (!image)
		return;
	if (device)
	{
		vkDeviceWaitIdle(device);
		free_image(image->image);
	}
	delete image;
}

void vulkan_image_draw(struct vulkan_image *image, SDL_Rect from, SDL_Rect to, SDL_Color tint)
{
	use_overlay(image->image.set);
	if (!recording)
		return;
	const float w = float(image->image.width), h = float(image->image.height);
	tint.a = 255;
	quad(to, float(from.x) / w, float(from.y) / h, float(from.x + from.w) / w, float(from.y + from.h) / h, tint);
}

bool vulkan_read(SDL_Surface *into)
{
	buffer readback;
	if (!recording || !make_buffer(readback, VkDeviceSize(extent.width) * extent.height * 4,
			VK_BUFFER_USAGE_TRANSFER_DST_BIT))
		return false;
	frame_resources &frame = frames[current];
	finish(&readback);
	vkWaitForFences(device, 1, &frame.done, VK_TRUE, UINT64_MAX);
	const int rows = SDL_min(into->h, int(extent.height)), columns = SDL_min(into->w, int(extent.width));
	for (int y = 0; y < rows; y++)
	{
		const uint32_t *from = (const uint32_t *)readback.mapped + size_t(y) * extent.width;
		uint32_t *to = (uint32_t *)((uint8_t *)into->pixels + size_t(y) * into->pitch);
		for (int x = 0; x < columns; x++)
			to[x] = from[x] | 0xFF000000u;    // (B8G8R8A8 is ARGB8888 in memory)
	}
	free_buffer(readback);
	read_already = true;
	return true;
}

void vulkan_present(void)
{
	frame_resources &frame = frames[current];
	if (!read_already && !finish(nullptr))
		return;
	read_already = false;
	if (!headless)
	{
		VkPresentInfoKHR info = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
		VkPresentIdKHR ids = { VK_STRUCTURE_TYPE_PRESENT_ID_KHR };
		const uint64_t id = ++present_id;
		if (measuring)
		{
			ids.swapchainCount = 1;
			ids.pPresentIds = &id;
			info.pNext = &ids;
		}
		info.waitSemaphoreCount = 1;
		info.pWaitSemaphores = &frame.rendered;
		info.swapchainCount = 1;
		info.pSwapchains = &swapchain;
		info.pImageIndices = &image_index;
		const VkResult shown = vkQueuePresentKHR(queue, &info);
		if (measuring && input_shown >= 0)
		{
			if (!waiter.joinable())
				waiter = std::thread(wait_presents);
			{
				std::lock_guard<std::mutex> hold(waiting_lock);
				waiting.push_back({ id, input_shown, microseconds() });
			}
			waiting_signal.notify_one();
		}
		if (shown == VK_ERROR_OUT_OF_DATE_KHR || shown == VK_SUBOPTIMAL_KHR)
			swapchain_stale = true;
	}
	current = (current + 1) % kFrames;
}

void vulkan_mark_input(void)
{
	// (the inputs read now go into the frame about to run, which the next picture presented shows)
	input_shown = microseconds();
}
