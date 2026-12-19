#include "../src/buffer_recovery.hpp"
#include <cstdio>

#define CHECK(condition) do { if (!(condition)) { std::puts(#condition); return 1; } } while (0)

struct FakeStream {
    UINT32 padding = 960, acquired = 0;
    int stops = 0, starts = 0;
    HRESULT reset_result = S_OK;
    HRESULT GetBufferSize(UINT32* size) { *size = 960; return S_OK; }
    HRESULT GetCurrentPadding(UINT32* value) { *value = padding; return S_OK; }
    HRESULT GetBuffer(UINT32 frames, BYTE**) { acquired = frames; return S_OK; }
    HRESULT Stop() { ++stops; return S_OK; }
    HRESULT Reset() { padding = 0; return reset_result; }
    HRESULT Start() { ++starts; return S_OK; }
};

int main()
{
    FakeStream stream;
    BufferRecovery recovery;
    UINT32 frames;
    BYTE* buffer = nullptr;
    const auto recover = [&](ULONGLONG now, bool follow = true) {
        frames = 480;
        return recovery.Recover(stream, stream, frames, &buffer, follow, now);
    };
    CHECK(recover(0, false) == AUDCLNT_E_BUFFER_TOO_LARGE && stream.stops == 0);
    recovery.SetPlaying(true);
    stream.padding = 900;
    CHECK(recover(0) == S_OK && frames == 60 && stream.acquired == 60);

    stream.padding = 960;
    CHECK(recover(0) == AUDCLNT_E_BUFFER_TOO_LARGE && stream.stops == 0);
    recovery.Acquired();
    CHECK(recover(490) == AUDCLNT_E_BUFFER_TOO_LARGE);
    CHECK(recover(989) == AUDCLNT_E_BUFFER_TOO_LARGE && stream.stops == 0);
    CHECK(recover(990) == S_OK && frames == 480 && stream.starts == 1);

    stream.padding = 960;
    CHECK(recover(1989, false) == AUDCLNT_E_BUFFER_TOO_LARGE);
    CHECK(recover(1990, false) == S_OK);
    stream.padding = 960;
    CHECK(recover(2990, false) == S_OK);
    stream.padding = 960;
    CHECK(recover(30989, false) == AUDCLNT_E_BUFFER_TOO_LARGE && stream.stops == 3);
    stream.reset_result = E_FAIL;
    CHECK(recover(30990, false) == E_FAIL && stream.starts == 4);
    return 0;
}
