/*
 * volume.h - Windows master volume control (Windows Vista and later, incl. 11).
 *
 * Thin C wrapper over the Core Audio API (IAudioEndpointVolume) acting on the
 * default playback device.
 *
 * Properties:
 *   - Every function is self-contained: it sets up and tears down what it
 *     needs, so you do not have to call any init/shutdown function.
 *   - COM-safe: if your program already initialized COM (in any apartment
 *     mode), that is respected and left untouched.
 *   - Thread-safe in the sense that no global state is used. Calls may be made
 *     from any thread.
 *   - No heap allocation. Output parameters may be NULL if you don't need them.
 *
 * Link with: ole32 (MSVC: ole32.lib, MinGW: -lole32)
 */

#ifndef VOLUME_H
#define VOLUME_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum VolumeStatus
    {
        VOLUME_OK = 0,
        VOLUME_ERR_INVALID_ARG, /* argument out of range                       */
        VOLUME_ERR_COM_INIT,    /* COM could not be initialized                */
        VOLUME_ERR_NO_DEVICE,   /* no default playback device available        */
        VOLUME_ERR_API          /* a Core Audio call failed                    */
    } VolumeStatus;

    /* Human-readable description of a status code (never NULL). */
    const char *volume_status_string(VolumeStatus status);

    /* Read the current volume (0-100) and/or mute state. Either pointer may be NULL. */
    VolumeStatus volume_get(int *percent, bool *muted);

    /*
     * Change the volume by a relative amount, delta in [-100, 100].
     * The result is clamped to 0-100. If the volume is raised (delta > 0) while
     * muted, the device is unmuted. new_percent may be NULL.
     */
    VolumeStatus volume_change(int delta, int *new_percent);

    /* Convenience wrappers: step must be in [0, 100]. new_percent may be NULL. */
    VolumeStatus volume_increase(int step, int *new_percent);
    VolumeStatus volume_decrease(int step, int *new_percent);

    /* Mute control. */
    VolumeStatus volume_set_mute(bool mute);
    VolumeStatus volume_toggle_mute(bool *now_muted); /* now_muted may be NULL */

#ifdef __cplusplus
}
#endif

#endif /* VOLUME_H */
