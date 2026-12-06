#include "lvmix/session/session_controller.hpp"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

using namespace lvmix::session;

namespace {

SessionController MakePodcastSession() {
  return SessionController(
      "s1",
      {
          {"cam-a", "Câmera 1", "camera", true},
          {"cam-b", "Câmera 2", "camera", true},
          {"vinheta-1", "Vinheta", "media", true},
      },
      {
          {"mic-a", "Microfone 1", -12.0, false},
          {"mic-b", "Microfone 2", -18.0, false},
      },
      {
          {"tarja-ana", false},
      });
}

void TestPreviewAndIdempotentTake() {
  auto ctrl = MakePodcastSession();
  ctrl.AdvanceClockNs(1'000'000'000ULL);

  // Estado inicial: cam-a em Programa, cam-b em Prévia, rev == 0
  auto snap0 = ctrl.GetSnapshot();
  assert(snap0.programSourceId == "cam-a");
  assert(snap0.previewSourceId == "cam-b");
  assert(snap0.rev == 0);

  // SetPreview("vinheta-1") -> rev 1
  const std::string cmdPreview = "11111111-1111-4111-8111-111111111111";
  auto r1 = ctrl.SetPreview({1, "s1", cmdPreview, 0}, "vinheta-1");
  assert(r1.applied && r1.error == ErrorCode::None && r1.rev == 1);

  // SetPreview("cam-b") -> rev 2
  const std::string cmdPreviewB = "22222222-2222-4222-8222-222222222222";
  auto r2 = ctrl.SetPreview({1, "s1", cmdPreviewB, 1}, "cam-b");
  assert(r2.applied && r2.rev == 2);

  // Take("cam-b", Cut, 0) -> rev 3
  ctrl.AdvanceClockNs(8'333'333'333ULL);
  const std::string cmdTake = "77777777-7777-4777-8777-777777777777";
  auto r3 = ctrl.Take({1, "s1", cmdTake, 2}, "cam-b", TransitionType::Cut, 0);
  assert(r3.applied && r3.error == ErrorCode::None && r3.rev == 3);
  assert(r3.programPtsNs == 8'333'333'333ULL);

  auto snap1 = ctrl.GetSnapshot();
  assert(snap1.programSourceId == "cam-b");
  assert(snap1.previewSourceId == "cam-a");

  // Repetição idêntica do mesmo cmdTake (mesmo após rev avançar) devolve resultado original!
  auto r3Repeat = ctrl.Take({1, "s1", cmdTake, 2}, "cam-b", TransitionType::Cut, 0);
  assert(r3Repeat.applied && r3Repeat.rev == 3 && r3Repeat.programPtsNs == 8'333'333'333ULL);
  assert(ctrl.GetSnapshot().rev == 3);

  // Reuso do mesmo cmdId com argumentos diferentes -> ID_CONFLICT
  auto rConflict = ctrl.Take({1, "s1", cmdTake, 3}, "cam-a", TransitionType::Cut, 0);
  assert(!rConflict.applied && rConflict.error == ErrorCode::IdConflict);

  // Revisão obsoleta -> STALE_REV
  auto rStale = ctrl.SetPreview({1, "s1", "33333333-3333-4333-8333-333333333333", 2}, "vinheta-1");
  assert(!rStale.applied && rStale.error == ErrorCode::StaleRev);
}

void TestDissolveBusyAndClockAdvance() {
  auto ctrl = MakePodcastSession();
  ctrl.AdvanceClockNs(2'000'000'000ULL);

  // Dissolve 300 ms em cam-b
  auto r1 = ctrl.Take({1, "s1", "44444444-4444-4444-8444-444444444444", 0}, "cam-b", TransitionType::Dissolve, 300);
  assert(r1.applied && r1.rev == 1);
  assert(ctrl.GetSnapshot().transitionActive);

  // Segundo Take durante a dissolução -> BUSY
  auto rBusy = ctrl.Take({1, "s1", "55555555-5555-4555-8555-555555555555", 1}, "cam-a", TransitionType::Cut, 0);
  assert(!rBusy.applied && rBusy.error == ErrorCode::Busy);

  // Avança 300 ms no relógio monotônico -> transição conclui e novo Take funciona
  ctrl.AdvanceClockNs(2'300'000'000ULL);
  assert(!ctrl.GetSnapshot().transitionActive);

  auto r2 = ctrl.Take({1, "s1", "66666666-6666-4666-8666-666666666666", 1}, "cam-a", TransitionType::Cut, 0);
  assert(r2.applied && r2.rev == 2);
}

void TestAudioDoesNotIncrementRev() {
  auto ctrl = MakePodcastSession();
  auto rBad = ctrl.SetAudio({1, "s1", "88888888-8888-4888-8888-888888888888", 0}, "mic-a", 15.0, false);
  assert(!rBad.applied && rBad.error == ErrorCode::InvalidArg);

  auto rOk = ctrl.SetAudio({1, "s1", "99999999-9999-4999-8999-999999999999", 0}, "mic-a", -6.0, true);
  assert(rOk.applied && rOk.rev == 0);
  auto snap = ctrl.GetSnapshot();
  assert(snap.rev == 0);
  assert(snap.audio[0].gainDb == -6.0 && snap.audio[0].muted == true);
}

void TestRecordingAndHighlightMarks() {
  auto ctrl = MakePodcastSession();
  ctrl.AdvanceClockNs(5'000'000'000ULL); // Sessão já está em 5 s

  // Marca antes de gravar deve falhar com INVALID_STATE
  auto rFail = ctrl.AddMark({1, "s1", "aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa", 0},
                            "bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb", "Fala antes da gravação");
  assert(!rFail.applied && rFail.error == ErrorCode::InvalidState);

  // Inicia gravação (STARTING -> worker confirma RUNNING em 5 s)
  const std::string recId = "830300e4-e0ff-4e74-8528-aa00961e877e";
  auto rRec = ctrl.SetRecording({1, "s1", "cccccccc-cccc-4ccc-8ccc-cccccccccccc", 0}, true, recId);
  assert(rRec.applied && rRec.rev == 1);
  assert(ctrl.GetSnapshot().recording.state == OutputState::Starting);

  ctrl.ConfirmOutputState(true, OutputState::Running);
  assert(ctrl.GetSnapshot().recording.state == OutputState::Running);

  // Avança 32 s a partir do início da gravação (5 s + 32 s = 37 s)
  ctrl.AdvanceClockNs(37'000'000'000ULL);
  auto rMark = ctrl.AddMark({1, "s1", "dddddddd-dddd-4ddd-8ddd-dddddddddddd", 1},
                            "8a2785d9-2c78-466b-b6dd-c3fa6a3bbb59",
                            "Por que começamos o podcast");
  assert(rMark.applied && rMark.rev == 2);
  assert(rMark.createdMark.has_value());
  assert(rMark.createdMark->atMs == 32000);
}

} // namespace

int main() {
  TestPreviewAndIdempotentTake();
  TestDissolveBusyAndClockAdvance();
  TestAudioDoesNotIncrementRev();
  TestRecordingAndHighlightMarks();
  std::cout << "[PASS] M0 SessionController contract suite (all assertions passed)\n";
  return 0;
}
