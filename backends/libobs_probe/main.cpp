#include "lvmix/session/session_controller.hpp"

#include <cassert>
#include <chrono>
#include <iostream>
#include <string>

#ifdef LVMIX_HAS_LIBOBS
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

  // Repetição idêntica devolve resultado original antes de verificar revisão
  auto rRepeat = ctrl.Take({1, "s-libobs", takeCmd, 1}, "cam-b", TransitionType::Cut, 0);
  assert(rRepeat.applied && rRepeat.rev == 2);

  // Reuso do UUID com outro payload -> ID_CONFLICT
  auto rConflict = ctrl.Take({1, "s-libobs", takeCmd, 2}, "cam-a", TransitionType::Cut, 0);
  assert(!rConflict.applied && rConflict.error == ErrorCode::IdConflict);

  // Revisão vencida -> STALE_REV
  auto rStale = ctrl.SetPreview({1, "s-libobs", "33333333-3333-4333-8333-333333333333", 1}, "cam-a");
  assert(!rStale.applied && rStale.error == ErrorCode::StaleRev);

  // Gravação + AddMark + GetSnapshot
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

int main() {
  const auto t0 = std::chrono::steady_clock::now();
  const bool contractOk = RunCommonSessionContract();
  const auto t1 = std::chrono::steady_clock::now();
  const auto contractUs = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();

#ifdef LVMIX_HAS_LIBOBS
  const char* obsVer = obs_get_version_string();
  const bool started = obs_startup("en-US", nullptr, nullptr);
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
  const int vres = started ? obs_reset_video(&ovi) : -1;
  if (started) {
    obs_shutdown();
  }
  std::cout << "{\"backend\":\"libobs\",\"sdk_available\":true,\"version\":\""
            << (obsVer ? obsVer : "unknown")
            << "\",\"obs_startup\":" << (started ? "true" : "false")
            << ",\"obs_reset_video_rc\":" << vres
            << ",\"contract_ok\":" << (contractOk ? "true" : "false")
            << ",\"contract_us\":" << contractUs << "}\n";
  return (contractOk && started && vres == OBS_VIDEO_SUCCESS) ? 0 : 1;
#else
  std::cout << "{\"backend\":\"libobs\",\"sdk_available\":false,"
            << "\"missing\":\"obs.h / obs.dll (OBS Studio SDK 33.0.3)\","
            << "\"contract_ok\":" << (contractOk ? "true" : "false")
            << ",\"contract_us\":" << contractUs << "}\n";
  return contractOk ? 0 : 2;
#endif
}
