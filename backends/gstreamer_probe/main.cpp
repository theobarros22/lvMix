#include "lvmix/session/session_controller.hpp"

#include <cassert>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

#ifdef LVMIX_HAS_GSTREAMER
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <psapi.h>
#include <gst/gst.h>
#endif

using namespace lvmix::session;

namespace {

bool RunCommonSessionContract() {
  SessionController ctrl(
      "s-gst",
      {
          {"cam-a", "Fonte A", "media", true},
          {"cam-b", "Fonte B", "media", true},
      },
      {
          {"mic-1", "Tom Contínuo", 0.0, false},
      });

  ctrl.AdvanceClockNs(1'000'000'000ULL);
  auto rPrev = ctrl.SetPreview({1, "s-gst", "11111111-1111-4111-8111-111111111111", 0}, "cam-b");
  assert(rPrev.applied && rPrev.rev == 1);

  const std::string takeCmd = "22222222-2222-4222-8222-222222222222";
  auto rTake = ctrl.Take({1, "s-gst", takeCmd, 1}, "cam-b", TransitionType::Cut, 0);
  assert(rTake.applied && rTake.rev == 2);

  auto rRepeat = ctrl.Take({1, "s-gst", takeCmd, 1}, "cam-b", TransitionType::Cut, 0);
  assert(rRepeat.applied && rRepeat.rev == 2);

  auto rConflict = ctrl.Take({1, "s-gst", takeCmd, 2}, "cam-a", TransitionType::Cut, 0);
  assert(!rConflict.applied && rConflict.error == ErrorCode::IdConflict);

  auto rStale = ctrl.SetPreview({1, "s-gst", "33333333-3333-4333-8333-333333333333", 1}, "cam-a");
  assert(!rStale.applied && rStale.error == ErrorCode::StaleRev);

  auto rRec = ctrl.SetRecording({1, "s-gst", "44444444-4444-4444-8444-444444444444", 2},
                                true, "830300e4-e0ff-4e74-8528-aa00961e877e");
  assert(rRec.applied);
  ctrl.ConfirmOutputState(true, OutputState::Running);
  ctrl.AdvanceClockNs(33'000'000'000ULL);
  auto rMark = ctrl.AddMark({1, "s-gst", "55555555-5555-4555-8555-555555555555", 3},
                            "8a2785d9-2c78-466b-b6dd-c3fa6a3bbb59", "Marca M0 GStreamer");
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
  std::string outPath = "build/bench_gst.mkv";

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

#ifdef LVMIX_HAS_GSTREAMER
  gst_init(&argc, &argv);
  guint major = 0, minor = 0, micro = 0, nano = 0;
  gst_version(&major, &minor, &micro, &nano);

  GstElementFactory* mfFactory = gst_element_factory_find("mfh264enc");
  GstElementFactory* x264Factory = gst_element_factory_find("x264enc");
  GstElementFactory* d3dCompFactory = gst_element_factory_find("d3d11compositor");
  std::string chosenEncoder = mfFactory ? "mfh264enc" : (x264Factory ? "x264enc" : "none");
  std::string compElem = d3dCompFactory ? "d3d11compositor" : "compositor";
  if (mfFactory) gst_object_unref(mfFactory);
  if (x264Factory) gst_object_unref(x264Factory);
  if (d3dCompFactory) gst_object_unref(d3dCompFactory);

  std::string aacElem = "avenc_aac";
  if (GstElementFactory* f = gst_element_factory_find("avenc_aac")) {
    gst_object_unref(f);
  } else {
    aacElem = "voaacenc";
  }

  // Pipeline sincronizada em tempo real (identity sync=true) com D3D11 + audiomixer + Matroska
  std::ostringstream pipeDesc;
  pipeDesc
      << "filesrc location=\"" << camAPath << "\" ! decodebin ! videoconvert ! videoscale ! "
      << "video/x-raw,width=1920,height=1080,framerate=30/1 ! identity sync=true ! queue max-size-buffers=8 ! comp.sink_0 "
      << "filesrc location=\"" << camBPath << "\" ! decodebin ! videoconvert ! videoscale ! "
      << "video/x-raw,width=1920,height=1080,framerate=30/1 ! identity sync=true ! queue max-size-buffers=8 ! comp.sink_1 "
      << compElem << " name=comp ! video/x-raw,width=1920,height=1080,framerate=30/1 ! videoconvert ! "
      << (chosenEncoder == "mfh264enc" ? "mfh264enc bitrate=6000 gop-size=60" : "x264enc bitrate=6000 key-int-max=60 speed-preset=ultrafast tune=zerolatency")
      << " ! h264parse ! queue max-size-time=2000000000 ! mux. "
      << "filesrc location=\"" << micPath << "\" ! wavparse ! audioconvert ! audioresample ! "
      << "audio/x-raw,rate=48000,channels=2 ! identity sync=true ! audiomixer name=amix ! " << aacElem
      << " ! aacparse ! queue max-size-time=2000000000 ! mux. "
      << "matroskamux name=mux ! filesink location=\"" << outPath << "\"";

  GError* err = nullptr;
  GstElement* pipeline = gst_parse_launch(pipeDesc.str().c_str(), &err);
  bool runOk = false;
  double elapsedS = 0.0;
  double cpuS = 0.0;
  double peakMb = 0.0;

  if (pipeline && !err) {
    GstElement* comp = gst_bin_get_by_name(GST_BIN(pipeline), "comp");
    GstPad* pad0 = comp ? gst_element_get_static_pad(comp, "sink_0") : nullptr;
    GstPad* pad1 = comp ? gst_element_get_static_pad(comp, "sink_1") : nullptr;
    if (pad0 && pad1) {
      g_object_set(pad0, "alpha", 1.0, "zorder", 1, NULL);
      g_object_set(pad1, "alpha", 0.0, "zorder", 0, NULL);
    }

    FILETIME ftC, ftE, ftK0, ftU0, ftK1, ftU1;
    GetProcessTimes(GetCurrentProcess(), &ftC, &ftE, &ftK0, &ftU0);
    const auto rStart = std::chrono::steady_clock::now();

    gst_element_set_state(pipeline, GST_STATE_PLAYING);
    const int intervalMs = (cuts > 0) ? (durationS * 1000) / (cuts + 1) : (durationS * 1000);
    for (int c = 0; c < cuts; ++c) {
      std::this_thread::sleep_for(std::chrono::milliseconds(intervalMs));
      if (pad0 && pad1) {
        const bool showB = (c % 2 == 0);
        g_object_set(pad0, "alpha", showB ? 0.0 : 1.0, NULL);
        g_object_set(pad1, "alpha", showB ? 1.0 : 0.0, NULL);
      }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(intervalMs));

    gst_element_send_event(pipeline, gst_event_new_eos());
    GstBus* bus = gst_element_get_bus(pipeline);
    GstMessage* msg = gst_bus_timed_pop_filtered(
        bus, 10 * GST_SECOND, static_cast<GstMessageType>(GST_MESSAGE_EOS | GST_MESSAGE_ERROR));
    if (msg) {
      if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_EOS) {
        runOk = true;
      } else if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR) {
        GError* busErr = nullptr;
        gchar* dbg = nullptr;
        gst_message_parse_error(msg, &busErr, &dbg);
        std::cerr << "GStreamer bus error: " << (busErr ? busErr->message : "unknown") << "\n";
        if (busErr) g_error_free(busErr);
        if (dbg) g_free(dbg);
      }
      gst_message_unref(msg);
    }
    if (bus) gst_object_unref(bus);
    gst_element_set_state(pipeline, GST_STATE_NULL);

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

    if (pad0) gst_object_unref(pad0);
    if (pad1) gst_object_unref(pad1);
    if (comp) gst_object_unref(comp);
  }
  if (err) {
    std::cerr << "GStreamer parse error: " << err->message << "\n";
    g_error_free(err);
  }
  if (pipeline) {
    gst_object_unref(pipeline);
  }

  std::cout << "{\"backend\":\"gstreamer\",\"sdk_available\":true,\"version\":\""
            << major << "." << minor << "." << micro
            << "\",\"chosen_encoder\":\"" << chosenEncoder << "\""
            << ",\"aac_encoder\":\"" << aacElem << "\""
            << ",\"run_ok\":" << (runOk ? "true" : "false")
            << ",\"elapsed_s\":" << elapsedS
            << ",\"cpu_s\":" << cpuS
            << ",\"peak_ram_mb\":" << peakMb
            << ",\"out_path\":\"" << outPath << "\""
            << ",\"contract_ok\":" << (contractOk ? "true" : "false")
            << ",\"contract_us\":" << contractUs << "}\n";
  return (contractOk && runOk) ? 0 : 1;
#else
  (void)argc; (void)argv; (void)durationS; (void)cuts; (void)camAPath; (void)camBPath; (void)micPath; (void)outPath;
  std::cout << "{\"backend\":\"gstreamer\",\"sdk_available\":false,"
            << "\"missing\":\"gst/gst.h / gstreamer-1.0 (GStreamer 1.x MSVC x86_64 SDK)\","
            << "\"contract_ok\":" << (contractOk ? "true" : "false")
            << ",\"contract_us\":" << contractUs << "}\n";
  return contractOk ? 0 : 2;
#endif
}
