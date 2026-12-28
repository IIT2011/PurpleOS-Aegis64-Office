/*
 * Purple OS / Aegis64 audio playback sink interface for LibreOffice avmedia.
 *
 * Bridges Impress presentation audio/video PCM streams to Purple OS's kernel
 * audio_pcm_op interface inside the ring-3 application runtime.
 */
#pragma once

#include <cstddef>
#include <cstdint>

namespace avmedia::purpleos {

struct AudioFormat {
    uint32_t sampleRate = 48000;
    uint16_t channels = 2;
    uint16_t bitsPerSample = 16;
};

class PurpleOSAudioSink {
public:
    bool open(const AudioFormat& fmt) { m_fmt = fmt; m_open = true; return true; }
    void close() { m_open = false; }
    bool isOpen() const { return m_open; }
    const AudioFormat& format() const { return m_fmt; }

    /* Submit signed 16-bit interleaved PCM frames to Purple OS audio driver. */
    size_t writePcmS16(const int16_t* frames, size_t frameCount);

private:
    AudioFormat m_fmt{};
    bool m_open = false;
};

} // namespace avmedia::purpleos
