/*
 * Purple OS / Aegis64 audio playback sink implementation for LibreOffice avmedia.
 *
 * Delegates raw signed 16-bit interleaved PCM frames directly to the verified
 * Aegis64 `SYS_AUDIO_PCM` (0x1124) syscall via `purpleos_audio_pcm_submit`
 * (chunked to the kernel's 16384-byte per-call limit).
 */
#include "purpleos_audio.hxx"
#include "../../vcl/purpleos/purpleos_bridge.h"

#include <cstdint>

extern "C" __attribute__((weak)) size_t purpleos_audio_submit_pcm_s16(
    const int16_t* frames,
    size_t frame_count,
    uint32_t sample_rate,
    uint16_t channels)
{
    (void)sample_rate;
    if (!frames || frame_count == 0 || channels == 0)
        return 0;
    const size_t bytesPerFrame = static_cast<size_t>(channels) * sizeof(int16_t);
    const size_t totalBytes = frame_count * bytesPerFrame;
    const uint8_t* ptr = reinterpret_cast<const uint8_t*>(frames);
    size_t sentBytes = 0;

    while (sentBytes < totalBytes)
    {
        size_t chunk = totalBytes - sentBytes;
        if (chunk > 16384)
            chunk = 16384;
        const int64_t r = purpleos_audio_pcm_submit(ptr + sentBytes, chunk);
        if (r <= 0)
            break;
        sentBytes += static_cast<size_t>(r);
    }
    return sentBytes / bytesPerFrame;
}

namespace avmedia::purpleos {

size_t PurpleOSAudioSink::writePcmS16(const int16_t* frames, size_t frameCount)
{
    if (!m_open || !frames || frameCount == 0)
        return 0;
    return purpleos_audio_submit_pcm_s16(
        frames,
        frameCount,
        m_fmt.sampleRate,
        m_fmt.channels);
}

} // namespace avmedia::purpleos
