#define MINIAUDIO_IMPLEMENTATION
#include "video.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>

extern "C" {
#include <libavformat/avformat.h>
#include <libavutil/hwcontext.h>
#include <libavutil/pixfmt.h>
}

videoply::videoply() = default;
videoply::~videoply() { cleanup(); }

void videoply::run_audio(AVPacket *packet) {
  int ret = avcodec_send_packet(audioCodecCtx, packet);
  if (ret < 0)
    return;

  while (avcodec_receive_frame(audioCodecCtx, frame) == 0) {
    double pts =
        frame->pts * av_q2d(formatCtx->streams[audioStreamIndex]->time_base);
    if (pts < seekTargetTime) {
      continue;
    }

    uint8_t *outData = nullptr;

    int outSamples = (int)av_rescale_rnd(
        swr_get_delay(swrCtx, frame->sample_rate) + frame->nb_samples, 48000,
        frame->sample_rate, AV_ROUND_UP);

    av_samples_alloc(&outData, NULL, 2, outSamples, AV_SAMPLE_FMT_S16, 0);

    int actualOut =
        swr_convert(swrCtx, &outData, outSamples, (const uint8_t **)frame->data,
                    frame->nb_samples);

    size_t sizeInBytes = actualOut * 2 * 2;
    std::lock_guard<std::mutex> lock(audioMutex);
    audioBuffer.insert(audioBuffer.end(), outData, outData + sizeInBytes);

    av_freep(&outData);
  }
}

void videoply::cleanup() {
  if (frame) {
    av_frame_free(&frame);
    frame = nullptr;
  }

  if (packet) {
    av_packet_free(&packet);
    packet = nullptr;
  }

  if (codecCtx) {
    avcodec_free_context(&codecCtx);
    codecCtx = nullptr;
  }

  if (hw_device_ctx) {
    av_buffer_unref(&hw_device_ctx);
    hw_device_ctx = nullptr;
  }

  if (formatCtx) {
    avformat_close_input(&formatCtx);
    formatCtx = nullptr;
  }

  if (swrCtx) {
    swr_free(&swrCtx);
    swrCtx = nullptr;
  }

  if (audioCodecCtx) {
    avcodec_free_context(&audioCodecCtx);
    audioCodecCtx = nullptr;
  }

  if (audioIntialized) {
    ma_device_uninit(&audioDevice);
    audioIntialized = false;
  }
};

bool videoply::open(const std::string &filepath) {
  cleanup();

  finished = false;
  audioClock.store(0.0);
  videoClock = 0.0;

  if (avformat_open_input(&formatCtx, filepath.c_str(), nullptr, nullptr) !=
      0) {
    std::cout << "FFmpeg: Failed to open file " + filepath;
    return false;
  }

  if (avformat_find_stream_info(formatCtx, nullptr) < 0) {
    std::cout << "Failed to find stream info";
    cleanup();
    return false;
  }

  videoStreamIndex = -1;
  for (unsigned int i = 0; i < formatCtx->nb_streams; i++) {
    if (formatCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
      videoStreamIndex = i;
      break;
    }
  }

  audioStreamIndex = -1;
  for (uint32_t i = 0; i < formatCtx->nb_streams; i++) {
    if (formatCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
      audioStreamIndex = i;
      break;
    }
  }

  if (audioStreamIndex < 0) {
    std::cout << "FFmpeg: no audio stream found";
    cleanup();
    return false;
  }

  if (videoStreamIndex < 0) {
    std::cout << "FFmpeg: no video stream found";
    cleanup();
    return false;
  }

  AVStream *videoStream = formatCtx->streams[videoStreamIndex];
  AVStream *audioStream = formatCtx->streams[audioStreamIndex];
  AVCodecParameters *codecParams = videoStream->codecpar;
  AVCodecParameters *audioCodecParams = audioStream->codecpar;

  audioCodec = avcodec_find_decoder(audioCodecParams->codec_id);
  if (!audioCodec) {
    std::cout << "FFmpeg : Unsupported audio codec";
    cleanup();
    return false;
  }

  codec = avcodec_find_decoder(codecParams->codec_id);

  hw_device_ctx = nullptr;
  if (!codec) {
    std::cout << "FFmpeg: Unsupported video codec";
    cleanup();
    return false;
  }

  codecCtx = avcodec_alloc_context3(codec);
  if (!codecCtx) {
    std::cout << "FFmpeg: Failed to allocate codec context";
    cleanup();
    return false;
  }

  for (int i = 0;; i++) {
    const AVCodecHWConfig *config = avcodec_get_hw_config(codec, i);
    if (!config)
      break;
    if (config->methods & AV_CODEC_HW_CONFIG_METHOD_HW_DEVICE_CTX &&
        config->device_type == AV_HWDEVICE_TYPE_VAAPI) {
      hw_pix_fmt = config->pix_fmt;
      break;
    }
  }

  if (av_hwdevice_ctx_create(&hw_device_ctx, AV_HWDEVICE_TYPE_VAAPI, nullptr,
                             nullptr, 0) < 0) {
    std::cout << "Failed to create VAAPI device context";
  }

  codecCtx->hw_device_ctx = av_buffer_ref(hw_device_ctx);

  codecCtx->get_format = [](AVCodecContext *ctx,
                            const enum AVPixelFormat *pix_fmts) {
    while (*pix_fmts != -1) {
      if (*pix_fmts == AV_PIX_FMT_VAAPI)
        return *pix_fmts;
      pix_fmts++;
    }
    return AV_PIX_FMT_NONE;
  };

  if (hw_pix_fmt == AV_PIX_FMT_NONE)
    hw_pix_fmt = codecCtx->pix_fmt;

  if (avcodec_parameters_to_context(codecCtx, codecParams) < 0) {
    std::cout << "FFmpeg failed to copy codec parameter";
    cleanup();
    return false;
  }

  if (avcodec_open2(codecCtx, codec, nullptr) < 0) {
    std::cout << "FFmpeg failed to open codec";
    cleanup();
    return false;
  }

  width = codecCtx->width;
  height = codecCtx->height;

  hw_pix_fmt = codecCtx->sw_pix_fmt;

  if (hw_pix_fmt == AV_PIX_FMT_NONE) {
    hw_pix_fmt = codecCtx->pix_fmt;
  }

  if (videoStream->avg_frame_rate.den != 0 &&
      videoStream->avg_frame_rate.num != 0) {
    frameRate = av_q2d(videoStream->avg_frame_rate);

  } else if (videoStream->r_frame_rate.den != 0 &&
             videoStream->r_frame_rate.num != 0) {
    frameRate = av_q2d(videoStream->r_frame_rate);
  } else {
    frameRate = 30.0;
  }

  frame = av_frame_alloc();
  packet = av_packet_alloc();

  if (!frame || !packet) {
    std::cout << "FFmpeg Failed to allocate frames/packet";
    cleanup();
    return false;
  }

  yPlaneBuffer.resize(width * height);
  uvPlaneBuffer.resize((width / 2) * (height / 2) * 2);

  std::cout << "FFmpeg Opened video " + filepath + "( " +
                   std::to_string(width) + "x" + std::to_string(height) +
                   " @ " + std::to_string(frameRate) + " fps) [GPU YUV->RGB]";

  audioCodecCtx = avcodec_alloc_context3(audioCodec);
  avcodec_parameters_to_context(audioCodecCtx, audioCodecParams);
  avcodec_open2(audioCodecCtx, audioCodec, nullptr);

  AVChannelLayout out_ch_layout;
  av_channel_layout_default(&out_ch_layout, 2);

  int swr_ret =
      swr_alloc_set_opts2(&swrCtx, &out_ch_layout, AV_SAMPLE_FMT_S16, 4800,
                          &audioCodecCtx->ch_layout, audioCodecCtx->sample_fmt,
                          audioCodecCtx->sample_rate, 0, NULL);

  if (swr_ret < 0) {
    std::cout << "FFmpeg Failed to allocate swr context";
    cleanup();
    return false;
  }

  swr_init(swrCtx);

  ma_device_config config = ma_device_config_init(ma_device_type_playback);
  config.playback.format = ma_format_s16;
  config.playback.channels = 2;
  config.sampleRate = 48000;
  config.dataCallback = audio_callback;
  config.pUserData = this;

  ma_device_init(NULL, &config, &audioDevice);
  ma_device_start(&audioDevice);
  audioIntialized = true;

  pts_seconds = frame->pts * av_q2d(audioStream->time_base);
  return true;
}

bool videoply::decodeNextFrame() {
  if (finished || !formatCtx || !codecCtx)
    return false;

  while (true) {
    int ret = av_read_frame(formatCtx, packet);
    if (ret < 0) {
      finished = true;
      return false;
    }

    if (packet->stream_index == audioStreamIndex) {
      run_audio(packet);
      av_packet_unref(packet);
      continue;
    }

    if (packet->stream_index != videoStreamIndex) {
      av_packet_unref(packet);
      continue;
    }

    ret = avcodec_send_packet(codecCtx, packet);
    av_packet_unref(packet);

    if (ret < 0)
      continue;

    ret = avcodec_receive_frame(codecCtx, frame);
    if (ret == AVERROR(EAGAIN))
      continue;

    if (ret < 0) {
      finished = true;
      return false;
    }

    if (frame->best_effort_timestamp != AV_NOPTS_VALUE) {
      videoClock = frame->best_effort_timestamp *
                   av_q2d(formatCtx->streams[videoStreamIndex]->time_base);

    } else if (frame->pts != AV_NOPTS_VALUE) {
      videoClock =
          frame->pts * av_q2d(formatCtx->streams[videoStreamIndex]->time_base);
    }

    if (videoClock < seekTargetTime) {
      continue;
    }

    AVFrame *sourceFrame = frame;
    AVFrame *sw_frame = nullptr;

    if (frame->format == AV_PIX_FMT_VAAPI) {
      sw_frame = av_frame_alloc();
      if (av_hwframe_transfer_data(sw_frame, frame, 0) < 0) {
        av_frame_free(&sw_frame);
        continue;
      }
      sourceFrame = sw_frame;
    }

    if (!sourceFrame->data[0]) {
      if (sw_frame)
        av_frame_free(&sw_frame);
      continue;
    }

    // it copy the YUV plane data to our buffer (gpu will do the color
    // conversion)
    AVPixelFormat actualFmt = (AVPixelFormat)sourceFrame->format;

    if (actualFmt == AV_PIX_FMT_NV12) {
      for (int row = 0; row < height; row++) {
        memcpy(yPlaneBuffer.data() + row * width,
               sourceFrame->data[0] + row * sourceFrame->linesize[0], width);
      }

      int uvHeight = height / 2;
      int uvRowBytes = (width / 2) * 2;
      for (int row = 0; row < uvHeight; row++) {
        memcpy(uvPlaneBuffer.data() + row * uvRowBytes,
               sourceFrame->data[1] + row * sourceFrame->linesize[1],
               uvRowBytes);
      }
    }

    else if (actualFmt == AV_PIX_FMT_YUV420P) {
      for (int row = 0; row < height; row++) {
        memcpy(yPlaneBuffer.data() + row * width,
               sourceFrame->data[0] + row * sourceFrame->linesize[0], width);
      }

      int uvWidth = width / 2;
      int uvHeight = height / 2;
      for (int row = 0; row < uvHeight; row++) {
        const uint8_t *uRow =
            sourceFrame->data[1] + row * sourceFrame->linesize[1];
        const uint8_t *vRow =
            sourceFrame->data[2] + row * sourceFrame->linesize[2];
        uint8_t *dst = uvPlaneBuffer.data() + row * uvWidth * 2;
        for (int col = 0; col < uvWidth; col++) {
          dst[col * 2 + 0] = uRow[col];
          dst[col * 2 + 1] = vRow[col];
        }
      }
    } else {
      std::cout << "FFmpeg Unsupported pixel format  " +
                       std::to_string(actualFmt) + "for GPU YUV_RGB";
      if (sw_frame)
        av_frame_free(&sw_frame);
      continue;
    }

    if (sw_frame) {
      av_frame_free(&sw_frame);
    }

    return true;
  }
}

void videoply::audio_callback(ma_device *pDevice, void *pOutput,
                              const void *pInput, ma_uint32 frameCount) {
  videoply *player = (videoply *)pDevice->pUserData;
  if (!player)
    return;

  std::lock_guard<std::mutex> lock(player->audioMutex);
  size_t bytesNeeded = frameCount * 2 * 2;
  size_t bytesToCopy = (std::min(bytesNeeded, player->audioBuffer.size()));

  if (bytesToCopy > 0) {
    memcpy(pOutput, player->audioBuffer.data(), bytesToCopy);

    player->audioBuffer.erase(player->audioBuffer.begin(),
                              player->audioBuffer.begin() + bytesToCopy);
  }

  player->audioClock.store(player->audioClock.load() +
                           (double)frameCount / 48000.0);
  double currentPTS = player->audioClock.load();
  player->audioClockBase.store(currentPTS);
  player->audioClockUpdateSystemTime.store(player->get_system_time());
}

void videoply::playpause() {
  if (!formatCtx || !codecCtx)
    return;

  if (isplaying) {

    ma_device_stop(&audioDevice);
    isplaying = false;
  } else {
    ma_device_start(&audioDevice);
    isplaying = true;
  }
}

void videoply::forward5Seconds() {
  if (!formatCtx || !codecCtx)
    return;

  double targetTime = videoClock + 5.0;

  if (formatCtx->duration != AV_NOPTS_VALUE) {
    double duration = (double)formatCtx->duration / AV_TIME_BASE;
    if (targetTime > duration)
      targetTime = duration;
  }

  int64_t seekTarget =
      (int64_t)(targetTime /
                av_q2d(formatCtx->streams[videoStreamIndex]->time_base));

  av_seek_frame(formatCtx, videoStreamIndex, seekTarget, AVSEEK_FLAG_BACKWARD);
  avcodec_flush_buffers(codecCtx);
  if (audioCodecCtx)
    avcodec_flush_buffers(audioCodecCtx);
  finished = false;
  videoClock = targetTime;
  audioClock.store(targetTime);
  audioClockBase.store(targetTime);
  audioClockUpdateSystemTime.store(get_system_time());
  seekTargetTime = targetTime;

  std::lock_guard<std::mutex> lock(audioMutex);
  audioBuffer.clear();
}

void videoply::backward5Seconds() {
  if (!formatCtx || !codecCtx)
    return;

  double targetTime = videoClock - 5.0;
  if (targetTime < 0.0)
    targetTime = 0.0;

  int64_t seekTarget =
      (int64_t)(targetTime /
                av_q2d(formatCtx->streams[videoStreamIndex]->time_base));
  av_seek_frame(formatCtx, videoStreamIndex, seekTarget, AVSEEK_FLAG_BACKWARD);
  avcodec_flush_buffers(codecCtx);
  if (audioCodecCtx)
    avcodec_flush_buffers(audioCodecCtx);
  finished = false;
  videoClock = targetTime;
  audioClock.store(targetTime);
  audioClockBase.store(targetTime);
  audioClockUpdateSystemTime.store(get_system_time());
  seekTargetTime = targetTime;

  std::lock_guard<std::mutex> lock(audioMutex);
  audioBuffer.clear();
}

double videoply::getProgressBar() {
  if (!formatCtx || !codecCtx)
    return 0.0;
  return videoClock;
}

double videoply::getTotalDuration() const {
  if (!formatCtx || formatCtx->duration == AV_NOPTS_VALUE)
    return 0.0;

  return (double)formatCtx->duration / AV_TIME_BASE;
}

void videoply::setProgressBar(double seconds) {
  if (!formatCtx || !codecCtx)
    return;

  double total = getTotalDuration();
  if (seconds < 0.0)
    seconds = 0.0;
  if (total > 0.0 && seconds > total)
    seconds = total;

  int64_t seekTarget =
      (int64_t)(seconds /
                av_q2d(formatCtx->streams[videoStreamIndex]->time_base));
  av_seek_frame(formatCtx, videoStreamIndex, seekTarget, AVSEEK_FLAG_BACKWARD);
  avcodec_flush_buffers(codecCtx);

  if (audioCodecCtx)
    avcodec_flush_buffers(audioCodecCtx);
  finished = false;
  videoClock = seconds;
  audioClock.store(seconds);
  audioClockBase.store(seconds);
  audioClockUpdateSystemTime.store(get_system_time());
  seekTargetTime = seconds;
  std::lock_guard<std::mutex> lock(audioMutex);
  audioBuffer.clear();
}

void videoply::restart() {
  if (formatCtx) {
    av_seek_frame(formatCtx, -1, 0, AVSEEK_FLAG_BACKWARD);
    avcodec_flush_buffers(codecCtx);
    if (audioCodecCtx)
      avcodec_flush_buffers(audioCodecCtx);
    finished = false;
    audioClock.store(0.0);
    audioClockBase.store(0.0);
    audioClockUpdateSystemTime.store(get_system_time());
    videoClock = 0.0;
    seekTargetTime = 0.0;

    std::lock_guard<std::mutex> lock(audioMutex);
    audioBuffer.clear();
  }
}
