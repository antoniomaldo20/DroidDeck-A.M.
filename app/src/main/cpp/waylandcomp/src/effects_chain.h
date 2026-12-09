#ifndef EFFECTS_CHAIN_H
#define EFFECTS_CHAIN_H
#define VK_USE_PLATFORM_ANDROID_KHR
#include <vulkan/vulkan.h>

void vkp_effects_bind_device(VkDevice dev, VkPhysicalDevice pd,
                             const VkPhysicalDeviceMemoryProperties *memprops);

int vkp_effects_sync(void);

int vkp_effects_active(void);

int vkp_effects_upscaling(void);
int vkp_effects_sharpening(void);
int vkp_effects_postprocessing(void);

VkFilter vkp_effects_blit_filter(void);

VkImage vkp_effects_run(VkCommandBuffer cmd, VkImage scene, int scene_w, int scene_h,
                        int out_w, int out_h, int *res_w, int *res_h);
int vkp_effects_prepare_generated(int in_w, int in_h, int out_w, int out_h);
void vkp_effects_release_generated_sources(void);
VkImage vkp_effects_run_before_generated(VkCommandBuffer cmd, VkImage scene, int w, int h,
                                         int *res_w, int *res_h);
VkImage vkp_effects_run_generated(VkCommandBuffer cmd, VkImage scene, int scene_w, int scene_h,
                                  int out_w, int out_h, int slot, int *res_w, int *res_h);

void vkp_effects_destroy(void);

void vkp_effects_forget_image(VkImage img);
VkImageView vkp_effects_framegen_image_view(VkImage img, int w, int h, VkFormat fmt);

void vkp_effects_set_formats(VkFormat scene_fmt, VkFormat target_fmt, int scene_is_pq);

/* Atomic graphics policy snapshot. Values use the same units as the legacy setters. */
struct vkp_graphics_profile {
    int scaling;
    int upscale_sharpness;
    int cas_enabled, cas_sharpness;
    int hdr_enabled;
    int deband_enabled, deband_strength;
    float brightness, contrast, gamma, saturation;
    int aa_mode, toon, crt, ntsc;
    const char *look;
};
void vkp_effects_set_profile(const struct vkp_graphics_profile *profile);

void vkp_effects_set_scaling(int mode);
void vkp_effects_set_upscale_sharpness(int pct);
void vkp_effects_set_cas(int enabled, int pct);
void vkp_effects_set_hdr(int enabled);
void vkp_effects_set_deband(int enabled, int pct);
void vkp_effects_set_screen(float brightness, float contrast, float gamma, float saturation,
                            int aa_mode, int toon, int crt, int ntsc);
void vkp_effects_set_look(const char *name);

#endif
