#include "audio.h"

#include <boost/container/small_vector.hpp>
#include <iostream>
#include <cstdlib>
#include <algorithm>


AudioEncoder::AudioEncoder(websocketpp::connection_hdl hdl,
                           PacketSender &sender)
    : hdl{hdl}, sender{sender} {
    set_data(0, 0, 0, 0, 0, 1);
}

AudioEncoder::~AudioEncoder() = default;

void AudioEncoder::set_data(uint64_t frame_num, int l, double m, int r,
                            double pwr, int channels, bool sam_locked,
                            float sam_offset_hz, float sam_quality) {
    packet["frame_num"] = frame_num;
    packet["l"] = l;
    packet["m"] = m;
    packet["r"] = r;
    packet["pwr"] = pwr;
    packet["channels"] = channels;
    packet["sam_locked"] = sam_locked;
    packet.erase("scale");
    packet.erase("pilot");
    packet.erase("cnr");
    // Only while mono SAM runs, so other modes do not carry the two floats.
    if (std::isnan(sam_offset_hz)) {
        packet.erase("sam_hz");
        packet.erase("sam_q");
    } else {
        packet["sam_hz"] = sam_offset_hz;
        packet["sam_q"]  = sam_quality;
    }
}

int AudioEncoder::send(const void *buffer, size_t bytes, unsigned) {
    try {
        packet["codec"] = codec_name;
        packet["data"] = json::binary(
            std::vector<uint8_t>((uint8_t *)buffer, (uint8_t *)buffer + bytes));
        auto cbor = json::to_cbor(packet);
        sender.send_binary_packet(hdl, cbor.data(), cbor.size());


        
        return 0;
    } catch (...) {
        return 1;
    }
}

FLAC__StreamEncoderWriteStatus
FlacEncoder::write_callback(const FLAC__byte buffer[], size_t bytes, unsigned samples,
                            unsigned current_frame) {
    if (samples > 0) {   // an audio frame (0 = the stream header)
        int s = 1;
        if (!scale_q_.empty()) { s = scale_q_.front(); scale_q_.pop_front(); }
        set_scale(s);
    }
    return send(buffer, bytes, current_frame)
               ? FLAC__STREAM_ENCODER_WRITE_STATUS_FATAL_ERROR
               : FLAC__STREAM_ENCODER_WRITE_STATUS_OK;
}

int FlacEncoder::process(int32_t *data, size_t size) {
    scale_q_.push_back(packet.value("scale", 1));
    while (scale_q_.size() > 8) scale_q_.pop_front();   // never written: keep it bounded
    return this->process_interleaved(data, size);
}

int FlacEncoder::finish_encoder() { return this->finish(); }

FlacEncoder::~FlacEncoder() { this->finish(); }

int PcmEncoder::process(int32_t *data, size_t size) {
    // `size` is frames-per-channel; `data` holds int32 interleaved samples.
    // The autorun loopback client is mono; the DRM helper's IQ tap is stereo
    // (I, Q), so the channel count set by set_data() decides the length.
    const size_t channels = std::max(1, packet.value("channels", 1));
    const size_t total = size * channels;
    pcm_buf.resize(total);
    for (size_t i = 0; i < total; ++i) {
        pcm_buf[i] = static_cast<int16_t>(std::clamp(data[i], -32768, 32767));
    }
    // int16 little-endian on the wire; matches Int16Array on the JS side.
    return send(pcm_buf.data(), pcm_buf.size() * sizeof(int16_t), 0);
}

int PcmEncoder::finish_encoder() { return 0; }

#ifdef HAS_LIBOPUS

OpusAudioEncoder::OpusAudioEncoder(websocketpp::connection_hdl hdl,
                                   PacketSender &sender,
                                   int samplerate,
                                   int channels)
    : AudioEncoder(hdl, sender)
{
    codec_name = "opus";
    opus_channels = (channels == 2) ? 2 : 1;
    int err = 0;

    // Opus only accepts these discrete rates: 8k, 12k, 16k, 24k, 48k
    static const int valid_opus_rates[] = {8000, 12000, 16000, 24000, 48000};
    opus_samplerate = *std::min_element(
        std::begin(valid_opus_rates), std::end(valid_opus_rates),
        [samplerate](int a, int b) {
            return std::abs(a - samplerate) < std::abs(b - samplerate);
        });

    encoder = opus_encoder_create(opus_samplerate, opus_channels, OPUS_APPLICATION_AUDIO, &err);
    if (!encoder || err != OPUS_OK) {
        std::cerr << "OpusAudioEncoder: failed to create encoder, err=" << err << "\n";
        encoder = nullptr;
        frame_size = 0;
        return;
    }

    // 20 ms frame (or 10ms = 480 samples at 48kHz)
    frame_size = opus_samplerate / 50;  // 20ms frames

    // Pre-allocate the reusable encode buffer (avoids a heap alloc every 20 ms)
    frame_buf.resize(frame_size * opus_channels);

    // Bitrate: 128 kbps for stereo, 80 kbps for mono
    int bitrate = (opus_channels == 2) ? 128000 : 80000;
    err = opus_encoder_ctl(encoder, OPUS_SET_BITRATE(bitrate));
    if (err != OPUS_OK) {
        std::cerr << "OpusAudioEncoder: failed to set bitrate, err=" << err << "\n";
    }
    
    // Initialization message commented out - uncomment to debug
    /*
    std::cout << "OpusAudioEncoder initialized: " 
              << opus_samplerate << " Hz, " 
              << opus_channels << " channel(s), "
              << bitrate << " bps\n";
    */
}

int OpusAudioEncoder::process(int32_t *data, size_t size)
{
    if (!encoder || frame_size == 0) {
        return 1;
    }

    // Convert int32 -> float (+-1.0) and queue it. Float, not int16: C-QUAM
    // hands over samples at in_scale x the int16 level, and the old clamp to
    // int16 capped AM-S at ~30 dB SNR at the AGC's output level.
    // `size` is frames-per-channel; input is interleaved if opus_channels==2.
    const size_t total = size * (size_t)opus_channels;
    const float k = 1.0f / (32768.0f * (float)in_scale);
    for (size_t i = 0; i < total; ++i) {
        partial_frames.emplace_back(std::clamp((float)data[i] * k, -1.0f, 1.0f));
    }

    unsigned char encoded_buf[4096];  // output buffer for one encoded Opus packet

    // Encode as many full frames as we have buffered
    while (partial_frames.size() >= frame_size * (size_t)opus_channels) {
        std::copy(partial_frames.begin(),
                  partial_frames.begin() + frame_size * (size_t)opus_channels,
                  frame_buf.begin());

        opus_int32 packet_sz =
            opus_encode_float(encoder,
                        frame_buf.data(),
                        static_cast<int>(frame_size),
                        encoded_buf,
                        static_cast<opus_int32>(sizeof(encoded_buf)));

        if (packet_sz > 1) {
            // Use AudioEncoder base to send over WebSocket/CBOR
            send(encoded_buf, static_cast<size_t>(packet_sz), 0);
        } else if (packet_sz < 0) {
            std::cerr << "OpusAudioEncoder: encode error " << packet_sz << "\n";
        }

        partial_frames.erase(
            partial_frames.begin(),
            partial_frames.begin() + frame_size * (size_t)opus_channels
        );
    }

    return 0;
}

OpusAudioEncoder::~OpusAudioEncoder()
{
    if (encoder) {
        opus_encoder_destroy(encoder);
        encoder = nullptr;
    }
}

int OpusAudioEncoder::finish_encoder()
{
    // Could flush remaining samples here if you really want
    return 0;
}

#endif // HAS_LIBOPUS


void FlacEncoder::configure_flac(FlacMode mode) {
    int blocksize = 1024;   // Default Balanced 1024; ~21ms @48k
    int level = 5;          // Default Balanced 5;
    int max_lpc = 10;       // Default Balanced 10;
    int min_part = 2;       // Default Balanced 2;
    int max_part = 4;       // Default Balanced 4;;
    bool verify = false;
    const char* apod = "tukey(0.5);partial_tukey(0.5);punchout_tukey(0.3)";
    bool mid_side = true;
    bool loose_ms = true;

    switch (mode) {
        case FlacMode::UltraLowLatency:
            blocksize = 256; // ~5.3ms @48k
            level = 3;
            max_lpc = 8;
            min_part = 2;
            max_part = 3;
            apod = "tukey(0.5);partial_tukey(0.5)";
            break;
        case FlacMode::LowBandwidth:
            blocksize = 4096; // ~85ms @48k
            level = 8;
            max_lpc = 12;
            min_part = 3;
            max_part = 6;
            apod = "tukey(0.5);partial_tukey(0.5);punchout_tukey(0.3);bartlett;flattop";
            break;
        case FlacMode::Balanced:
        default:
            break;
    }

    this->set_verify(verify);
    this->set_streamable_subset(true);
    this->set_compression_level(level);
    this->set_blocksize(blocksize);
    this->set_do_mid_side_stereo(mid_side);
    this->set_loose_mid_side_stereo(loose_ms);
    this->set_apodization(apod);
    this->set_max_lpc_order(max_lpc);
    this->set_min_residual_partition_order(min_part);
    this->set_max_residual_partition_order(max_part);
}