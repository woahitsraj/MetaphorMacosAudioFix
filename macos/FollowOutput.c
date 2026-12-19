#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const AudioObjectPropertyAddress output = {
    kAudioHardwarePropertyDefaultOutputDevice, kAudioObjectPropertyScopeGlobal, 0
};
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static CFMutableSetRef playback;

static void route(const void *value, void *context)
{
    AudioUnit unit = (AudioUnit)value;
    AudioDeviceID current = 0, target = *(AudioDeviceID *)context;
    UInt32 size = sizeof(current);
    if (AudioUnitGetProperty(unit, kAudioOutputUnitProperty_CurrentDevice, 0, 0, &current, &size) == noErr &&
        current == target) return;
    OSStatus status = AudioUnitSetProperty(unit, kAudioOutputUnitProperty_CurrentDevice, 0, 0, &target, sizeof(target));
    fprintf(stderr, "[MetaphorAudio] Output change %u -> %u, status %d\n", current, target, status);
}

static void followDefault(void)
{
    pthread_mutex_lock(&lock);
    AudioDeviceID target = 0;
    UInt32 size = sizeof(target);
    if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &output, 0, NULL, &size, &target) == noErr && target)
        CFSetApplyFunction(playback, route, &target);
    pthread_mutex_unlock(&lock);
}

static bool winePlayback(AudioUnit unit, void *caller)
{
    const char *app = getenv("SteamAppId");
    if (!app) app = getenv("STEAM_COMPAT_APP_ID");
    if (!app || strcmp(app, "2679460")) return false;
    Dl_info info;
    if (!dladdr(caller, &info) || !info.dli_fname) return false;
    const char *name = strrchr(info.dli_fname, '/');
    if (!name || strcmp(name + 1, "winecoreaudio.so")) return false;
    UInt32 enabled = 0, size = sizeof(enabled);
    return AudioUnitGetProperty(unit, kAudioOutputUnitProperty_EnableIO, kAudioUnitScope_Output, 0,
                                &enabled, &size) == noErr && enabled;
}

static OSStatus startPlayback(AudioUnit unit)
{
    if (winePlayback(unit, __builtin_return_address(0))) {
        static dispatch_once_t once;
        dispatch_once(&once, ^{
            pthread_mutex_lock(&lock);
            playback = CFSetCreateMutable(NULL, 0, NULL);
            pthread_mutex_unlock(&lock);
            OSStatus status = AudioObjectAddPropertyListenerBlock(kAudioObjectSystemObject, &output,
                dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^(UInt32 count, const AudioObjectPropertyAddress *changes) {
                    followDefault();
                });
            fprintf(stderr, "[MetaphorAudio] Watching macOS output, status %d\n", status);
        });
        pthread_mutex_lock(&lock);
        CFSetAddValue(playback, unit);
        pthread_mutex_unlock(&lock);
        followDefault();
    }
    return AudioOutputUnitStart(unit);
}

static OSStatus disposePlayback(AudioComponentInstance unit)
{
    pthread_mutex_lock(&lock);
    if (playback) CFSetRemoveValue(playback, unit);
    pthread_mutex_unlock(&lock);
    return AudioComponentInstanceDispose(unit);
}

__attribute__((used, section("__DATA,__interpose")))
static const struct { const void *replacement, *original; } audioRouting[] = {
    { startPlayback, AudioOutputUnitStart },
    { disposePlayback, AudioComponentInstanceDispose }
};
