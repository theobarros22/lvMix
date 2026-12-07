#include "lvmix/session/session_controller.hpp"

#include <cassert>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

#ifdef LVMIX_HAS_LIBOBS
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <psapi.h>
#include <obs.h>
#endif

using namespace lvmix::session;

namespace {

bool RunCommonSessionContract() {
  SessionController ctrl(
      "s-libobs",
      {
          {"cam-a", "Fonte A", "media", true},
          {"cam-b", "Fonte B", "media", true},
      },
      {
          {"mic-1", "Tom Contínuo", 0.0, false},
      });

  ctrl.AdvanceClockNs(1'000'000'000ULL);
  auto rPrev = ctrl.SetPreview({1, "s-libobs", "11111111-1111-4111-8111-111111111111", 0}, "cam-b");
  assert(rPrev.applied && rPrev.rev == 1);

  const std::string takeCmd = "22222222-2222-4222-8222-222222222222";
  auto rTake = ctrl.Take({1, "s-libobs", takeCmd, 1}, "cam-b", TransitionType::Cut, 0);
  assert(rTake.applied && rTake.rev == 2);

  auto rRepeat = ctrl.Take({1, "s-libobs", takeCmd, 1}, "cam-b", TransitionType::Cut, 0);
  assert(rRepeat.applied && rRepeat.rev == 2);

  auto rConflict = ctrl.Take({1, "s-libobs", takeCmd, 2}, "cam-a", TransitionType::Cut, 0);
  assert(!rConflict.applied && rConflict.error == ErrorCode::IdConflict);

  auto rStale = ctrl.SetPreview({1, "s-libobs", "33333333-3333-4333-8333-333333333333", 1}, "cam-a");
  assert(!rStale.applied && rStale.error == ErrorCode::StaleRev);

  auto rRec = ctrl.SetRecording({1, "s-libobs", "44444444-4444-4444-8444-444444444444", 2},
                                true, "830300e4-e0ff-4e74-8528-aa00961e877e");
  assert(rRec.applied);
  ctrl.ConfirmOutputState(true, OutputState::Running);
  ctrl.AdvanceClockNs(33'000'000'000ULL);
  auto rMark = ctrl.AddMark({1, "s-libobs", "55555555-5555-4555-8555-555555555555", 3},
                            "8a2785d9-2c78-466b-b6dd-c3fa6a3bbb59", "Marca M0 libobs");
  assert(rMark.applied && rMark.createdMark && rMark.createdMark->atMs == 32000);

  auto snap = ctrl.GetSnapshot();
  assert(snap.programSourceId == "cam-b");
  assert(snap.audio[0].muted == false);
  assert(snap.marks.size() == 1);
  return true;
}

} // namespace

int main(int argc, char* argv[]) {
  int durationS = 8;
  int cuts = 4;
  std::string camAPath = "bench/artifacts/source-cam-a.mp4";
  std::string camBPath = "bench/artifacts/source-cam-b.mp4";
  std::string micPath = "bench/artifacts/mic-continuous.wav";
  std::string outPath = "build/bench_libobs.mkv";

  for (int i = 1; i + 1 < argc; i += 2) {
    std::string k = argv[i];
    std::string v = argv[i + 1];
    if (k == "--duration") durationS = std::atoi(v.c_str());
    else if (k == "--cuts") cuts = std::atoi(v.c_str());
    else if (k == "--cam-a") camAPath = v;
    else if (k == "--cam-b") camBPath = v;
    else if (k == "--mic") micPath = v;
    else if (k == "--out") outPath = v;
  }

  const auto t0 = std::chrono::steady_clock::now();
  const bool contractOk = RunCommonSessionContract();
  const auto t1 = std::chrono::steady_clock::now();
  const auto contractUs = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();

#ifdef LVMIX_HAS_LIBOBS
  SetDllDirectoryW(L"J:\\deps\\obs-studio\\bin\\64bit");
  const char* obsVer = obs_get_version_string();
  const bool started = obs_startup("en-US", nullptr, nullptr);
  if (started) {
    obs_add_data_path("J:/deps/obs-studio/data/libobs/");
    obs_add_module_path("J:/deps/obs-studio/core/%module%",
                        "J:/deps/obs-studio/data/obs-plugins/%module%");
  }

  obs_video_info ovi{};
  ovi.graphics_module = "libobs-d3d11";
  ovi.fps_num = 30;
  ovi.fps_den = 1;
  ovi.base_width = 1920;
  ovi.base_height = 1080;
  ovi.output_width = 1920;
  ovi.output_height = 1080;
  ovi.output_format = VIDEO_FORMAT_NV12;
  ovi.adapter = 0;
  ovi.gpu_conversion = true;
  ovi.colorspace = VIDEO_CS_709;
  ovi.range = VIDEO_RANGE_PARTIAL;
  ovi.scale_type = OBS_SCALE_BILINEAR;
  const int vres = started ? obs_reset_video(&ovi) : -1;

  obs_audio_info oai{};
  oai.samples_per_sec = 48000;
  oai.speakers = SPEAKERS_STEREO;
  const bool ares = (started && vres == OBS_VIDEO_SUCCESS) ? obs_reset_audio(&oai) : false;

  if (started && vres == OBS_VIDEO_SUCCESS && ares) {
    const char* mods[] = {"obs-ffmpeg", "obs-x264", "obs-nvenc", "obs-transitions"};
    for (const char* m : mods) {
      obs_module_t* mod = nullptr;
      std::string dllPath = std::string("J:/deps/obs-studio/core/") + m + "/" + m + ".dll";
      std::string dataPath = std::string("J:/deps/obs-studio/data/obs-plugins/") + m;
      if (obs_open_module(&mod, dllPath.c_str(), dataPath.c_str()) == MODULE_SUCCESS && mod) {
        obs_init_module(mod);
      }
    }
    obs_post_load_modules();
  }

  const bool hasFfmpegMux = obs_get_output_flags("ffmpeg_muxer") != 0;
  const bool hasX264 = obs_get_encoder_caps("obs_x264") != 0;
  const bool hasNvenc = obs_get_encoder_caps("obs_nvenc_h264_tex") != 0 || obs_get_encoder_caps("jim_nvenc") != 0;

  bool runOk = false;
  std::string chosenEncoder = "none";
  double elapsedS = 0.0;
  double cpuS = 0.0;
  double peakMb = 0.0;

  if (started && vres == OBS_VIDEO_SUCCESS && ares && hasFfmpegMux) {
    obs_scene_t* sceneA = obs_scene_create("SceneA");
    obs_scene_t* sceneB = obs_scene_create("SceneB");

    obs_data_t* sA = obs_data_create();
    obs_data_set_string(sA, "local_file", camAPath.c_str());
    obs_data_set_bool(sA, "looping", true);
    obs_source_t* srcA = obs_source_create("ffmpeg_source", "cam-a", sA, nullptr);
    obs_data_release(sA);

    obs_data_t* sB = obs_data_create();
    obs_data_set_string(sB, "local_file", camBPath.c_str());
    obs_data_set_bool(sB, "looping", true);
    obs_source_t* srcB = obs_source_create("ffmpeg_source", "cam-b", sB, nullptr);
    obs_data_release(sB);

    obs_data_t* sM = obs_data_create();
    obs_data_set_string(sM, "local_file", micPath.c_str());
    obs_data_set_bool(sM, "looping", true);
    obs_source_t* srcMic = obs_source_create("ffmpeg_source", "mic-1", sM, nullptr);
    obs_data_release(sM);

    obs_scene_add(sceneA, srcA);
    obs_scene_add(sceneB, srcB);

    obs_source_t* trans = obs_source_create("cut_transition", "cut", nullptr, nullptr);
    obs_set_output_source(0, trans);
    obs_set_output_source(1, srcMic);
    obs_transition_set(trans, obs_scene_get_source(sceneA));

    const char* vEncId = hasNvenc ? (obs_get_encoder_caps("obs_nvenc_h264_tex") ? "obs_nvenc_h264_tex" : "jim_nvenc") : "obs_x264";
    chosenEncoder = vEncId;

    obs_data_t* vEncCfg = obs_data_create();
    obs_data_set_int(vEncCfg, "bitrate", 6000);
    obs_data_set_int(vEncCfg, "keyint_sec", 2);
    obs_encoder_t* vEnc = obs_video_encoder_create(vEncId, "v_enc", vEncCfg, nullptr);
    obs_data_release(vEncCfg);

    obs_data_t* aEncCfg = obs_data_create();
    obs_data_set_int(aEncCfg, "bitrate", 160);
    obs_encoder_t* aEnc = obs_audio_encoder_create("ffmpeg_aac", "a_enc", aEncCfg, 0, nullptr);
    obs_data_release(aEncCfg);

    obs_encoder_set_video(vEnc, obs_get_video());
    obs_encoder_set_audio(aEnc, obs_get_audio());

    obs_data_t* outCfg = obs_data_create();
    obs_data_set_string(outCfg, "path", outPath.c_str());
    obs_output_t* out = obs_output_create("ffmpeg_muxer", "mkv_out", outCfg, nullptr);
    obs_data_release(outCfg);

    obs_output_set_video_encoder(out, vEnc);
    obs_output_set_audio_encoder(out, aEnc, 0);

    FILETIME ftC, ftE, ftK0, ftU0, ftK1, ftU1;
    GetProcessTimes(GetCurrentProcess(), &ftC, &ftE, &ftK0, &ftU0);
    const auto rStart = std::chrono::steady_clock::now();

    if (obs_output_start(out)) {
      const int intervalMs = (cuts > 0) ? (durationS * 1000) / (cuts + 1) : (durationS * 1000);
      for (int c = 0; c < cuts; ++c) {
        std::this_thread::sleep_for(std::chrono::milliseconds(intervalMs));
        obs_source_t* target = (c % 2 == 0) ? obs_scene_get_source(sceneB) : obs_scene_get_source(sceneA);
        obs_transition_start(trans, OBS_TRANSITION_MODE_AUTO, 0, target);
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(intervalMs));
      obs_output_stop(out);
      for (int w = 0; w < 50 && obs_output_active(out); ++w) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
      }
      runOk = !obs_output_active(out);
    }

    const auto rEnd = std::chrono::steady_clock::now();
    GetProcessTimes(GetCurrentProcess(), &ftC, &ftE, &ftK1, &ftU1);
    elapsedS = std::chrono::duration<double>(rEnd - rStart).count();
    auto toSec = [](const FILETIME& ft) -> double {
      ULARGE_INTEGER u;
      u.LowPart = ft.dwLowDateTime;
      u.HighPart = ft.dwHighDateTime;
      return static_cast<double>(u.QuadPart) / 10'000'000.0;
    };
    cpuS = (toSec(ftK1) - toSec(ftK0)) + (toSec(ftU1) - toSec(ftU0));

    PROCESS_MEMORY_COUNTERS pmc{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
      peakMb = static_cast<double>(pmc.PeakWorkingSetSize) / (1024.0 * 1024.0);
    }

    obs_set_output_source(0, nullptr);
    obs_set_output_source(1, nullptr);
    obs_output_release(out);
    obs_encoder_release(vEnc);
    obs_encoder_release(aEnc);
    obs_source_release(trans);
    obs_source_release(srcA);
    obs_source_release(srcB);
    obs_source_release(srcMic);
    obs_scene_release(sceneA);
    obs_scene_release(sceneB);
  }

  if (started) {
    obs_shutdown();
  }
  std::cout << "{\"backend\":\"libobs\",\"sdk_available\":true,\"version\":\""
            << (obsVer ? obsVer : "unknown")
            << "\",\"obs_startup\":" << (started ? "true" : "false")
            << ",\"obs_reset_video_rc\":" << vres
            << ",\"obs_reset_audio\":" << (ares ? "true" : "false")
            << ",\"has_ffmpeg_muxer\":" << (hasFfmpegMux ? "true" : "false")
            << ",\"has_obs_x264\":" << (hasX264 ? "true" : "false")
            << ",\"has_nvenc\":" << (hasNvenc ? "true" : "false")
            << ",\"chosen_encoder\":\"" << chosenEncoder << "\""
            << ",\"run_ok\":" << (runOk ? "true" : "false")
            << ",\"elapsed_s\":" << elapsedS
            << ",\"cpu_s\":" << cpuS
            << ",\"peak_ram_mb\":" << peakMb
            << ",\"out_path\":\"" << outPath << "\""
            << ",\"contract_ok\":" << (contractOk ? "true" : "false")
            << ",\"contract_us\":" << contractUs << "}\n";
  return (contractOk && runOk) ? 0 : 1;
#else
  (void)durationS; (void)cuts; (void)camAPath; (void)camBPath; (void)micPath; (void)outPath;
  std::cout << "{\"backend\":\"libobs\",\"sdk_available\":false,"
            << "\"missing\":\"obs.h / obs.dll (OBS Studio SDK 33.0.3)\","
            << "\"contract_ok\":" << (contractOk ? "true" : "false")
            << ",\"contract_us\":" << contractUs << "}\n";
  return contractOk ? 0 : 2;
#endif
}
