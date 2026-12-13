#pragma once

#ifdef __cplusplus
extern "C" {
#endif

int physx_init_with_driver(void* driver, int pid, unsigned long long module_base);
void physx_set_cache_mode(int mode);
void physx_set_current_map_key(unsigned int map_key);
void physx_set_refresh_interval_ms(int interval_ms);
void physx_set_diagnostics_enabled(int enabled);
void physx_set_dynamic_interest(float x,float y,float z,float radius_cm);
void physx_wake_dynamic();
void physx_record_skill_hit();
int physx_ready();
// BVH 提交代际。上层可见性缓存的失效判据之一,只在几何真变了(rtcCommitScene)时递增。
unsigned long long physx_scene_generation();
unsigned long long physx_static_generation();
unsigned long long physx_heightfield_generation();
unsigned long long physx_dynamic_generation();
int physx_trace_scene(float from_x, float from_y, float from_z,
                      float to_x, float to_y, float to_z);
// Render-only nonblocking query: -1 = busy/unavailable, 0 = clear, 1 = blocked.
int physx_try_trace_scene(float from_x, float from_y, float from_z,
                         float to_x, float to_y, float to_z);
// layer: 0 clear, 1 skill (assigned by SceneManager), 2 dynamic, 3 terrain, 4 static.
int physx_trace_scene_ex(float from_x,float from_y,float from_z,
                        float to_x,float to_y,float to_z,int nonblocking,int* layer);
int physx_collect_debug_lines(float center_x,
                              float center_y,
                              float center_z,
                              float radius_cm,
                              float* out_lines,
                              int max_lines);
void physx_shutdown();

#ifdef __cplusplus
}
#endif
