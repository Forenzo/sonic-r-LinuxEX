/* Desktop counterpart to the Android GLES backend's profiling hooks. */
#ifndef SONICR_ANDROID
#include <stdint.h>
#include <SDL.h>

uint64_t g_perfLogicNs = 0;
uint64_t g_perfWaitCapNs = 0;

uint64_t GetTimeNs(void)
{
    const uint64_t counter = SDL_GetPerformanceCounter();
    const uint64_t frequency = SDL_GetPerformanceFrequency();
    if (!frequency)
        return 0;
    return (counter / frequency) * UINT64_C(1000000000)
         + (uint64_t)((long double)(counter % frequency)
                      * 1000000000.0L / frequency);
}
#endif
