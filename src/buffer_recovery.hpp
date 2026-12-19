#pragma once

#include <algorithm>
#include <optional>
#include <windows.h>
#include <audioclient.h>

// Adapted from blorp8813's MIT-licensed recovery logic (see LICENSE).
// https://github.com/blorp8813/Metaphor-ReFantazio-Complete-Audio-Patch/blob/v1.0.1/src/buffer_recovery.hpp
struct BufferRecovery {
    void SetPlaying(bool playing)
    {
        playing_ = playing;
        full_since_.reset();
    }

    void Acquired() { full_since_.reset(); }

    template<class Client, class Renderer>
    HRESULT Recover(Client& client, Renderer& renderer, UINT32& frames, BYTE** buffer,
                    bool follow_output, ULONGLONG now)
    {
        const auto retry = [&]() -> HRESULT {
            UINT32 padding = 0;
            HRESULT hr = client.GetCurrentPadding(&padding);
            if (FAILED(hr)) return hr;
            if (padding >= capacity_) return AUDCLNT_E_BUFFER_TOO_LARGE;
            const UINT32 available = std::min(frames, capacity_ - padding);
            hr = renderer.GetBuffer(available, buffer);
            if (SUCCEEDED(hr)) frames = available;
            return hr;
        };

        if (!capacity_) {
            const HRESULT hr = client.GetBufferSize(&capacity_);
            if (FAILED(hr)) return hr;
        }
        HRESULT hr = retry();
        if (hr != AUDCLNT_E_BUFFER_TOO_LARGE || !playing_) return hr;

        // Let transient macOS handoffs drain before interrupting the stream.
        if (!full_since_) full_since_ = now;
        if (follow_output && now - *full_since_ < 500) return hr;
        if ((restarts_[2] && now - *restarts_[2] < 1000) ||
            (restarts_[0] && now - *restarts_[0] < 30000)) return hr;

        restarts_[0] = restarts_[1];
        restarts_[1] = restarts_[2];
        restarts_[2] = now;

        hr = client.Stop();
        if (FAILED(hr)) return hr;
        playing_ = false;
        const HRESULT reset = client.Reset();
        hr = client.Start();
        if (FAILED(hr)) return hr;
        playing_ = true;
        if (FAILED(reset)) return reset;
        return retry();
    }

private:
    UINT32 capacity_ = 0;
    bool playing_ = false;
    std::optional<ULONGLONG> full_since_;
    std::optional<ULONGLONG> restarts_[3];
};
