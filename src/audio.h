#ifndef AUDIO_H
#define AUDIO_H

#include <string>
#include <vector>
#include <cstdlib>
#include <cmath>
#include <deque>

#include <nlohmann/json.hpp>
using json = nlohmann::json;

#include "FLAC++/encoder.h"
#include "FLAC++/metadata.h"


// FLAC tuning modes for latency vs bandwidth
enum class FlacMode {
    UltraLowLatency,  // ~256-512 blocksize
    Balanced,         // ~1024 blocksize
    LowBandwidth      // ~4096 blocksize
};

#ifdef HAS_LIBOPUS
#include <opus/opus.h>
#endif

#include "client.h"

class AudioEncoder {
  public:
    AudioEncoder(websocketpp::connection_hdl hdl, PacketSender& sender);
    void set_data(uint64_t frame_num, int l, double m, int r, double pwr, int channels = 1, bool sam_locked = false,
                  float sam_offset_hz = NAN, float sam_quality = NAN);
    virtual int process(int32_t *data, size_t size) = 0;
    virtual int finish_encoder() = 0;
    // Wide IQ: "iqx" = this stream's rate as a multiple of the 12 kHz one
    // (absent when 1), "iqx_busy" = a wider width was asked for but every
    // wide slot is taken. The page rebuilds its decoder when iqx changes.
    void set_iq_meta(int scale, bool busy) {
        if (scale > 1) packet["iqx"] = scale; else packet.erase("iqx");
        if (busy) packet["iqx_busy"] = true; else packet.erase("iqx_busy");
    }
    // audio_scale: this packet's samples are N x the legacy level (the page
    // divides by N right after decoding). Absent = 1. set_data() clears it,
    // so only a path that calls set_scale() after it labels its packets.
    void set_scale(int scale) {
        if (scale > 1) packet["scale"] = scale; else packet.erase("scale");
    }
    // C-QUAM: true while the server plays stereo (25 Hz pilot present and
    // clean). Drives the page's QUAM button, since the server notches the
    // pilot out of the audio. Only stereo AM packets carry it (set_data clears).
    void set_pilot(bool on) { packet["pilot"] = on; }
    // AM: passband carrier-to-noise in dB, as the AM AGC measures it.
    // Only AM packets carry it.
    void set_cnr(float db) { packet["cnr"] = std::round(db * 10.0f) / 10.0f; }
    // The int32 samples given to process() are N x the int16 level (extra
    // resolution). Opus divides it back out and encodes float, so the level
    // on the wire is unchanged; codecs without a scale label ignore it.
    virtual void set_input_scale(int) {}
    const std::string &codec() const { return codec_name; }
    virtual ~AudioEncoder();

  protected:
    int send(const void *buffer, size_t bytes, unsigned current_frame);
    websocketpp::connection_hdl hdl;
    PacketSender& sender;

    json packet;   // no ZSTD stream anymore
    // Codec label attached to every audio packet so the browser knows which
    // decoder produced `data`.  This lets the server swap a client's codec at
    // runtime (e.g. FLAC→Opus when C-QUAM is enabled) and have the frontend
    // rebuild its decoder in lock-step with the frames.  Subclasses override.
    std::string codec_name{"flac"};
};

class FlacEncoder : public AudioEncoder, public FLAC::Encoder::Stream {
  public:
    FlacEncoder(websocketpp::connection_hdl hdl, PacketSender& sender)
        : AudioEncoder(hdl, sender), FLAC::Encoder::Stream() {
        codec_name = "flac";
        const char* m = std::getenv("FLAC_MODE");
        if (m && std::string(m) == "UltraLowLatency") configure_flac(FlacMode::UltraLowLatency);
        else if (m && std::string(m) == "LowBandwidth") configure_flac(FlacMode::LowBandwidth);
        else configure_flac(FlacMode::Balanced);
    }
    ~FlacEncoder();

    // Configure encoder for latency/bandwidth tradeoff
    void configure_flac(FlacMode mode);


  protected:
    virtual FLAC__StreamEncoderWriteStatus
    write_callback(const FLAC__byte buffer[], size_t bytes, unsigned samples,
                   unsigned current_frame);
    int finish_encoder();
    int process(int32_t *data, size_t size);
    // libFLAC writes a block only once the NEXT one has started arriving, so
    // a written frame belongs to an earlier process() call than the packet
    // fields describe. The "scale" label is the one field that must match
    // the samples exactly (a wrong 1 plays a x16 frame 24 dB loud): queue it
    // per process() and attach it as each audio frame is written.
    std::deque<int> scale_q_;
};

// Raw PCM "encoder": clamps the demodulated int32 samples to int16 and ships
// them little-endian with no compression. Used only by the internal autorun
// loopback client so decoding never pays a FLAC/Opus encode cost. Lossless and
// trivial — exactly what a decoder wants, and cheapest for the P-cores.
class PcmEncoder : public AudioEncoder {
  public:
    PcmEncoder(websocketpp::connection_hdl hdl, PacketSender& sender)
        : AudioEncoder(hdl, sender) {
        codec_name = "pcm";
    }
    ~PcmEncoder() override = default;

  protected:
    int process(int32_t *data, size_t size) override;
    int finish_encoder() override;

  private:
    std::vector<int16_t> pcm_buf;  // reused per-call output buffer
};

#ifdef HAS_LIBOPUS
class OpusAudioEncoder : public AudioEncoder {
public:
  OpusAudioEncoder(websocketpp::connection_hdl hdl,
                   PacketSender& sender,
                   int samplerate,
                   int channels = 1);
  ~OpusAudioEncoder();

  // Return the actual sample rate used by the Opus encoder
  int get_sample_rate() const { return opus_samplerate; }
  int get_channels() const { return opus_channels; }
  void set_input_scale(int scale) override { in_scale = scale > 1 ? scale : 1; }

protected:
  ::OpusEncoder* encoder = nullptr;        // libopus encoder handle
  size_t frame_size = 0;                  // samples per frame
  std::deque<float> partial_frames;       // buffered interleaved samples (+-1.0)
  std::vector<float> frame_buf;           // reused encode buffer (avoids per-frame alloc)
  int in_scale = 1;                       // see AudioEncoder::set_input_scale
  int opus_samplerate = 48000;            // actual encoder sample rate (8–48 kHz)
  int opus_channels = 1;                  // 1=mono, 2=stereo

  int finish_encoder() override;
  int process(int32_t *data, size_t size) override;
};
#endif

#endif