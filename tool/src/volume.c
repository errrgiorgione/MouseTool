#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <initguid.h> // asbolutely necessary to stay on top
#include <windows.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <math.h>
#include <stdio.h>
#include "../include/volume.h"
#include "../../shared/include/logs.h"

static char logMessage[LEN_LOG_MESSAGES] = {0};

typedef struct VolumeCtx
{
    IMMDeviceEnumerator *enumerator;
    IMMDevice *device;
    IAudioEndpointVolume *endpoint;
    bool com_owned; /* true if we must call CoUninitialize */
} VolumeCtx;

static void ctx_close(VolumeCtx *ctx)
{
    if (ctx->endpoint)
    {
        IAudioEndpointVolume_Release(ctx->endpoint);
        ctx->endpoint = NULL;
    }
    if (ctx->device)
    {
        IMMDevice_Release(ctx->device);
        ctx->device = NULL;
    }
    if (ctx->enumerator)
    {
        IMMDeviceEnumerator_Release(ctx->enumerator);
        ctx->enumerator = NULL;
    }
    if (ctx->com_owned)
    {
        CoUninitialize();
        ctx->com_owned = false;
    }
}

/* On failure, ctx is fully cleaned up and safe to discard. */
static VolumeStatus ctx_open(VolumeCtx *ctx)
{
    HRESULT hr;

    ctx->enumerator = NULL;
    ctx->device = NULL;
    ctx->endpoint = NULL;
    ctx->com_owned = false;

    hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (hr == S_OK || hr == S_FALSE)
    {
        ctx->com_owned = true; // balanced by CoUninitialize
    }
    else if (hr != RPC_E_CHANGED_MODE)
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s %s. %s 0x%08lX\n", "[WARNING]", volume_status_string(VOLUME_ERR_COM_INIT), "Error:", (unsigned long)hr);
        writeLogToFile(logMessage);
        setWarningFlag(TRUE);
        return VOLUME_ERR_COM_INIT;
    }
    /* RPC_E_CHANGED_MODE: the caller already initialized COM with another
       apartment model. That is fine; use it and do not uninitialize. */

    hr = CoCreateInstance(&CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL,
                          &IID_IMMDeviceEnumerator, (void **)&ctx->enumerator);
    if (FAILED(hr))
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s %s. Step 1. %s 0x%08lX\n", "[WARNING]", volume_status_string(VOLUME_ERR_API), "Error:", (unsigned long)hr);
        writeLogToFile(logMessage);
        setWarningFlag(TRUE);
        ctx_close(ctx);
        return VOLUME_ERR_API;
    }

    hr = IMMDeviceEnumerator_GetDefaultAudioEndpoint(ctx->enumerator, eRender,
                                                     eMultimedia, &ctx->device);
    if (FAILED(hr))
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s %s. Step 2. %s 0x%08lX\n", "[WARNING]", volume_status_string((hr == E_NOTFOUND) ? VOLUME_ERR_NO_DEVICE : VOLUME_ERR_API), "Error:", (unsigned long)hr);
        writeLogToFile(logMessage);
        setWarningFlag(TRUE);
        ctx_close(ctx);
        return (hr == E_NOTFOUND) ? VOLUME_ERR_NO_DEVICE : VOLUME_ERR_API;
    }

    hr = IMMDevice_Activate(ctx->device, &IID_IAudioEndpointVolume, CLSCTX_ALL,
                            NULL, (void **)&ctx->endpoint);
    if (FAILED(hr))
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "%s %s. Step 3. %s 0x%08lX\n", "[WARNING]", volume_status_string(VOLUME_ERR_API), "Error:", (unsigned long)hr);
        writeLogToFile(logMessage);
        setWarningFlag(TRUE);
        ctx_close(ctx);
        return VOLUME_ERR_API;
    }

    return VOLUME_OK;
}

static VolumeStatus read_state(const VolumeCtx *ctx, int *percent, bool *muted)
{
    float scalar = 0.0f;
    BOOL m = FALSE;
    int pct;

    HRESULT hr = IAudioEndpointVolume_GetMasterVolumeLevelScalar(ctx->endpoint, &scalar);
    if (FAILED(hr))
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "[WARNING] Failed to read volume level. Error: 0x%08lX\n", (unsigned long)hr);
        writeLogToFile(logMessage);
        setWarningFlag(TRUE);
        return VOLUME_ERR_API;
    }

    hr = IAudioEndpointVolume_GetMute(ctx->endpoint, &m);
    if (FAILED(hr))
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "[WARNING] Failed to read mute state. Error: 0x%08lX\n", (unsigned long)hr);
        writeLogToFile(logMessage);
        setWarningFlag(TRUE);
        return VOLUME_ERR_API;
    }

    pct = (int)lroundf(scalar * 100.0f);
    if (pct < 0)
        pct = 0;
    if (pct > 100)
        pct = 100;

    *percent = pct;
    *muted = (m != FALSE);
    return VOLUME_OK;
}

static VolumeStatus write_volume(const VolumeCtx *ctx, int percent)
{
    HRESULT hr = IAudioEndpointVolume_SetMasterVolumeLevelScalar(ctx->endpoint, (float)percent / 100.0f, NULL);

    if (FAILED(hr))
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "[WARNING] Failed to change volume. Error: 0x%08lX\n", (unsigned long)hr);
        writeLogToFile(logMessage);
        setWarningFlag(TRUE);
        return VOLUME_ERR_API;
    }
    return VOLUME_OK;
}

static VolumeStatus write_mute(const VolumeCtx *ctx, bool mute)
{
    HRESULT hr = IAudioEndpointVolume_SetMute(ctx->endpoint, mute ? TRUE : FALSE, NULL);

    if (FAILED(hr))
    {
        snprintf(logMessage, LEN_LOG_MESSAGES, "[WARNING] Failed to change mute state. Error: 0x%08lX\n", (unsigned long)hr);
        writeLogToFile(logMessage);
        setWarningFlag(TRUE);
        return VOLUME_ERR_API;
    }
    return VOLUME_OK;
}

/* ------------------------------------------------------------------------ */
/* Public API                                                                */
/* ------------------------------------------------------------------------ */

const char *volume_status_string(VolumeStatus status)
{
    switch (status)
    {
    case VOLUME_OK:
        return "success";
    case VOLUME_ERR_INVALID_ARG:
        return "invalid argument";
    case VOLUME_ERR_COM_INIT:
        return "COM initialization failed";
    case VOLUME_ERR_NO_DEVICE:
        return "no default playback device";
    case VOLUME_ERR_API:
        return "Core Audio call failed";
    default:
        return "unknown status";
    }
}

VolumeStatus volume_get(int *percent, bool *muted)
{
    VolumeCtx ctx;
    int p = 0;
    bool m = false;
    VolumeStatus st = ctx_open(&ctx);

    if (st != VOLUME_OK)
        return st;

    st = read_state(&ctx, &p, &m);
    ctx_close(&ctx);

    if (st == VOLUME_OK)
    {
        if (percent)
            *percent = p;
        if (muted)
            *muted = m;
    }
    return st;
}

VolumeStatus volume_change(int delta, int *new_percent)
{
    VolumeCtx ctx;
    int cur = 0, target;
    bool muted = false;
    VolumeStatus st;

    if (delta < -100 || delta > 100)
        return VOLUME_ERR_INVALID_ARG;

    st = ctx_open(&ctx);
    if (st != VOLUME_OK)
        return st;

    st = read_state(&ctx, &cur, &muted);
    if (st != VOLUME_OK)
    {
        ctx_close(&ctx);
        return st;
    }

    target = cur + delta; /* cur in [0,100], delta in [-100,100]: no overflow */
    if (target < 0)
        target = 0;
    if (target > 100)
        target = 100;

    st = write_volume(&ctx, target);
    if (st == VOLUME_OK && delta > 0 && target > 0 && muted)
    {
        st = write_mute(&ctx, false);
    }
    ctx_close(&ctx);

    if (st == VOLUME_OK && new_percent)
        *new_percent = target;
    return st;
}

VolumeStatus volume_increase(int step, int *new_percent)
{
    if (step < 0 || step > 100)
        return VOLUME_ERR_INVALID_ARG;
    return volume_change(step, new_percent);
}

VolumeStatus volume_decrease(int step, int *new_percent)
{
    if (step < 0 || step > 100)
        return VOLUME_ERR_INVALID_ARG;
    return volume_change(-step, new_percent);
}

VolumeStatus volume_set_mute(bool mute)
{
    VolumeCtx ctx;
    VolumeStatus st = ctx_open(&ctx);

    if (st != VOLUME_OK)
        return st;

    st = write_mute(&ctx, mute);
    ctx_close(&ctx);
    return st;
}

VolumeStatus volume_toggle_mute(bool *now_muted)
{
    VolumeCtx ctx;
    int pct = 0;
    bool muted = false;
    VolumeStatus st = ctx_open(&ctx);

    if (st != VOLUME_OK)
        return st;

    st = read_state(&ctx, &pct, &muted);
    if (st == VOLUME_OK)
        st = write_mute(&ctx, !muted);
    ctx_close(&ctx);

    if (st == VOLUME_OK && now_muted)
        *now_muted = !muted;
    return st;
}
