#include "lvmix/session/session_controller.hpp"

#include <cassert>
#include <chrono>
#include <iostream>
#include <string>

#ifdef LVMIX_HAS_GSTREAMER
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

  // Repetição idêntica devolve resultado original antes de verificar revisão
  auto rRepeat = ctrl.Take({1, "s-gst", takeCmd, 1}, "cam-b", TransitionType::Cut, 0);
  assert(rRepeat.applied && rRepeat.rev == 2);

  // Reuso do UUID com outro payload -> ID_CONFLICT
  auto rConflict = ctrl.Take({1, "s-gst", takeCmd, 2}, "cam-a", TransitionType::Cut, 0);
  assert(!rConflict.applied && rConflict.error == ErrorCode::IdConflict);

  // Revisão vencida -> STALE_REV
  auto rStale = ctrl.SetPreview({1, "s-gst", "33333333-3333-4333-8333-333333333333", 1}, "cam-a");
  assert(!rStale.applied && rStale.error == ErrorCode::StaleRev);

  // Gravação + AddMark + GetSnapshot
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
  const auto t0 = std::chrono::steady_clock::now();
  const bool contractOk = RunCommonSessionContract();
  const auto t1 = std::chrono::steady_clock::now();
  const auto contractUs = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();

#ifdef LVMIX_HAS_GSTREAMER
  gst_init(&argc, &argv);
  guint major = 0, minor = 0, micro = 0, nano = 0;
  gst_version(&major, &minor, &micro, &nano);
  GstElement* comp = gst_element_factory_make("d3d11compositor", "comp");
  GstElement* mix = gst_element_factory_make("audiomixer", "mix");
  GstElement* split = gst_element_factory_make("splitmuxsink", "split");
  const bool pluginsOk = (comp != nullptr && mix != nullptr && split != nullptr);
  if (comp) gst_object_unref(comp);
  if (mix) gst_object_unref(mix);
  if (split) gst_object_unref(split);
  std::cout << "{\"backend\":\"gstreamer\",\"sdk_available\":true,\"version\":\""
            << major << "." << minor << "." << micro
            << "\",\"plugins_ok\":" << (pluginsOk ? "true" : "false")
            << ",\"contract_ok\":" << (contractOk ? "true" : "false")
            << ",\"contract_us\":" << contractUs << "}\n";
  return (contractOk && pluginsOk) ? 0 : 1;
#else
  (void)argc;
  (void)argv;
  std::cout << "{\"backend\":\"gstreamer\",\"sdk_available\":false,"
            << "\"missing\":\"gst/gst.h / gstreamer-1.0 (GStreamer 1.x MSVC x86_64 SDK)\","
            << "\"contract_ok\":" << (contractOk ? "true" : "false")
            << ",\"contract_us\":" << contractUs << "}\n";
  return contractOk ? 0 : 2;
#endif
}
