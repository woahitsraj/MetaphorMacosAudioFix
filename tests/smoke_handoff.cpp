#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <spatialaudioclient.h>
#include <cstdio>

#define CHECK(call) do { HRESULT hr = (call); if (FAILED(hr)) { \
    std::printf("%s failed: %08lx\n", #call, hr); return 1; } } while (0)

int main()
{
    CHECK(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
    if (!LoadLibraryW(L"MetaphorAudioFix.asi")) return 1;
    Sleep(500);
    IMMDeviceEnumerator* devices = nullptr;
    IMMDevice* output = nullptr;
    ISpatialAudioClient* client = nullptr;
    ISpatialAudioObjectRenderStream* stream = nullptr;
    CHECK(CoCreateInstance(CLSID_MMDeviceEnumerator, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&devices)));
    CHECK(devices->GetDefaultAudioEndpoint(eRender, eConsole, &output));
    CHECK(output->Activate(__uuidof(ISpatialAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&client)));

    WAVEFORMATEX format{WAVE_FORMAT_IEEE_FLOAT, 1, 48000, 192000, 4, 32, 0};
    UINT32 max_frames = 0;
    CHECK(client->GetMaxFrameCount(&format, &max_frames));
    SpatialAudioObjectRenderStreamActivationParams params{};
    params.ObjectFormat = &format;
    params.StaticObjectTypeMask = AudioObjectType_FrontLeft;
    params.EventHandle = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    params.Category = AudioCategory_GameEffects;
    PROPVARIANT prop{};
    prop.vt = VT_BLOB;
    prop.blob = {sizeof(params), reinterpret_cast<BYTE*>(&params)};
    CHECK(client->ActivateSpatialAudioStream(&prop, __uuidof(ISpatialAudioObjectRenderStream),
                                             reinterpret_cast<void**>(&stream)));
    // Overfill before and after Start, then verify that playback events resume.
    for (int i = 0; i < 80; ++i) {
        if (i == 30) CHECK(stream->Start());
        if (i >= 60 && WaitForSingleObject(params.EventHandle, 1000) != WAIT_OBJECT_0) return 1;
        UINT32 count = 0, frames = 0;
        CHECK(stream->BeginUpdatingAudioObjects(&count, &frames));
        if (!frames || frames > max_frames) return 1;
        CHECK(stream->EndUpdatingAudioObjects());
    }
    CHECK(stream->Stop());
    stream->Release();
    CloseHandle(params.EventHandle);
    client->Release();
    output->Release();
    devices->Release();
    CoUninitialize();
    return 0;
}
