#include "lvmix/session/session_controller.hpp"

#include <cctype>
#include <cmath>
#include <sstream>
#include <utility>

namespace lvmix::session {

const char* ErrorCodeToString(ErrorCode code) {
  switch (code) {
    case ErrorCode::None:
      return "Applied";
    case ErrorCode::UnsupportedVersion:
      return "UNSUPPORTED_VERSION";
    case ErrorCode::InvalidArg:
      return "INVALID_ARG";
    case ErrorCode::UnknownSource:
      return "UNKNOWN_SOURCE";
    case ErrorCode::StaleRev:
      return "STALE_REV";
    case ErrorCode::Busy:
      return "BUSY";
    case ErrorCode::IdConflict:
      return "ID_CONFLICT";
    case ErrorCode::AccessDenied:
      return "ACCESS_DENIED";
    case ErrorCode::InvalidState:
      return "INVALID_STATE";
  }
  return "UNKNOWN";
}

bool SessionController::IsValidUuid(const std::string& value) {
  if (value.size() != 36) {
    return false;
  }
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (i == 8 || i == 13 || i == 18 || i == 23) {
      if (value[i] != '-') {
        return false;
      }
    } else if (!std::isxdigit(static_cast<unsigned char>(value[i]))) {
      return false;
    }
  }
  return true;
}

SessionController::SessionController(
    std::string sessionId,
    std::vector<SourceState> initialSources,
    std::vector<AudioChannelState> initialAudio,
    std::vector<OverlayState> initialOverlays)
    : sessionId_(std::move(sessionId)),
      sources_(std::move(initialSources)),
      audio_(std::move(initialAudio)),
      overlays_(std::move(initialOverlays)) {
  if (!sources_.empty()) {
    programSourceId_ = sources_[0].id;
    previewSourceId_ = sources_.size() > 1 ? sources_[1].id : sources_[0].id;
  }
}

void SessionController::RefreshTransitionLocked() {
  if (transitionActive_ && programPtsNs_ >= transitionEndPtsNs_) {
    transitionActive_ = false;
    transitionEndPtsNs_ = 0;
  }
}

void SessionController::AdvanceClockNs(std::uint64_t newPtsNs) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (newPtsNs > programPtsNs_) {
    programPtsNs_ = newPtsNs;
  }
  RefreshTransitionLocked();
}

std::optional<CommandResult> SessionController::ValidateHeaderAndCache(
    const CommandHeader& hdr,
    const std::string& signature,
    bool checkRev) {
  if (hdr.version != kContractVersion) {
    return CommandResult{false, ErrorCode::UnsupportedVersion, "Unsupported contract version", rev_, programPtsNs_, std::nullopt};
  }
  if (hdr.sessionId != sessionId_) {
    return CommandResult{false, ErrorCode::AccessDenied, "Session mismatch", rev_, programPtsNs_, std::nullopt};
  }
  if (!IsValidUuid(hdr.cmdId)) {
    return CommandResult{false, ErrorCode::InvalidArg, "cmdId must be a valid UUID", rev_, programPtsNs_, std::nullopt};
  }

  auto it = idempotencyCache_.find(hdr.cmdId);
  if (it != idempotencyCache_.end()) {
    if (it->second.signature == signature) {
      return it->second.result;
    }
    return CommandResult{false, ErrorCode::IdConflict, "cmdId reused with different arguments", rev_, programPtsNs_, std::nullopt};
  }

  if (checkRev && hdr.expectedRev != rev_) {
    return CommandResult{false, ErrorCode::StaleRev, "expectedRev does not match current revision", rev_, programPtsNs_, std::nullopt};
  }
  return std::nullopt;
}

CommandResult SessionController::StoreAndReturn(
    const std::string& cmdId,
    const std::string& signature,
    CommandResult result) {
  idempotencyCache_[cmdId] = CachedCommand{signature, result};
  return result;
}

CommandResult SessionController::SetPreview(const CommandHeader& hdr, const std::string& sourceId) {
  std::lock_guard<std::mutex> lock(mutex_);
  RefreshTransitionLocked();

  const std::string sig = "SetPreview:" + sourceId;
  if (auto early = ValidateHeaderAndCache(hdr, sig)) {
    return *early;
  }

  bool found = false;
  for (const auto& s : sources_) {
    if (s.id == sourceId) {
      found = true;
      break;
    }
  }
  if (!found) {
    return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::UnknownSource, "Unknown sourceId", rev_, programPtsNs_, std::nullopt});
  }

  previewSourceId_ = sourceId;
  ++rev_;
  ++eventSeq_;
  return StoreAndReturn(hdr.cmdId, sig, CommandResult{true, ErrorCode::None, "Applied", rev_, programPtsNs_, std::nullopt});
}

CommandResult SessionController::Take(
    const CommandHeader& hdr,
    const std::string& sourceId,
    TransitionType transition,
    std::uint32_t durationMs) {
  std::lock_guard<std::mutex> lock(mutex_);
  RefreshTransitionLocked();

  std::ostringstream oss;
  oss << "Take:" << sourceId << ":" << static_cast<int>(transition) << ":" << durationMs;
  const std::string sig = oss.str();

  if (auto early = ValidateHeaderAndCache(hdr, sig)) {
    return *early;
  }

  if (transitionActive_) {
    return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::Busy, "Transition already in progress", rev_, programPtsNs_, std::nullopt});
  }

  if (transition == TransitionType::Cut && durationMs != 0) {
    return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::InvalidArg, "Cut requires durationMs == 0", rev_, programPtsNs_, std::nullopt});
  }
  if (transition == TransitionType::Dissolve && durationMs != kDissolveDurationMs) {
    return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::InvalidArg, "Dissolve requires durationMs == 300 in pilot profile", rev_, programPtsNs_, std::nullopt});
  }

  if (sourceId != previewSourceId_) {
    return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::InvalidArg, "Take requires sourceId to match current preview", rev_, programPtsNs_, std::nullopt});
  }

  const std::string previousProgram = programSourceId_;
  programSourceId_ = sourceId;
  if (!previousProgram.empty()) {
    previewSourceId_ = previousProgram;
  }

  if (transition == TransitionType::Dissolve) {
    transitionActive_ = true;
    transitionEndPtsNs_ = programPtsNs_ + static_cast<std::uint64_t>(durationMs) * 1'000'000ULL;
  }

  ++rev_;
  ++eventSeq_;
  return StoreAndReturn(hdr.cmdId, sig, CommandResult{true, ErrorCode::None, "Applied", rev_, programPtsNs_, std::nullopt});
}

CommandResult SessionController::SetOverlay(
    const CommandHeader& hdr,
    const std::string& overlayId,
    bool visible) {
  std::lock_guard<std::mutex> lock(mutex_);
  RefreshTransitionLocked();

  const std::string sig = "SetOverlay:" + overlayId + ":" + (visible ? "1" : "0");
  if (auto early = ValidateHeaderAndCache(hdr, sig)) {
    return *early;
  }

  for (auto& ov : overlays_) {
    if (ov.id == overlayId) {
      ov.visible = visible;
      ++rev_;
      ++eventSeq_;
      return StoreAndReturn(hdr.cmdId, sig, CommandResult{true, ErrorCode::None, "Applied", rev_, programPtsNs_, std::nullopt});
    }
  }
  return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::UnknownSource, "Unknown overlayId", rev_, programPtsNs_, std::nullopt});
}

CommandResult SessionController::SetAudio(
    const CommandHeader& hdr,
    const std::string& inputId,
    double gainDb,
    bool muted) {
  std::lock_guard<std::mutex> lock(mutex_);
  RefreshTransitionLocked();

  std::ostringstream oss;
  oss << "SetAudio:" << inputId << ":" << gainDb << ":" << (muted ? "1" : "0");
  const std::string sig = oss.str();

  if (auto early = ValidateHeaderAndCache(hdr, sig)) {
    return *early;
  }

  if (!std::isfinite(gainDb) || gainDb < kMinGainDb || gainDb > kMaxGainDb) {
    return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::InvalidArg, "gainDb must be between -60 and +12 dB", rev_, programPtsNs_, std::nullopt});
  }

  for (auto& ch : audio_) {
    if (ch.inputId == inputId) {
      ch.gainDb = gainDb;
      ch.muted = muted;
      // Contrato v1: ajuste de áudio não incrementa rev de configuração visual.
      ++eventSeq_;
      return StoreAndReturn(hdr.cmdId, sig, CommandResult{true, ErrorCode::None, "Applied", rev_, programPtsNs_, std::nullopt});
    }
  }
  return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::UnknownSource, "Unknown audio inputId", rev_, programPtsNs_, std::nullopt});
}

CommandResult SessionController::SetRecording(
    const CommandHeader& hdr,
    bool enabled,
    const std::string& recordingId) {
  std::lock_guard<std::mutex> lock(mutex_);
  RefreshTransitionLocked();

  const std::string sig = "SetRecording:" + std::string(enabled ? "1" : "0") + ":" + recordingId;
  if (auto early = ValidateHeaderAndCache(hdr, sig)) {
    return *early;
  }

  if (enabled) {
    if (!IsValidUuid(recordingId)) {
      return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::InvalidArg, "recordingId must be a valid UUID", rev_, programPtsNs_, std::nullopt});
    }
    if (recording_.state == OutputState::Starting || recording_.state == OutputState::Running) {
      return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::Busy, "Recording already active", rev_, programPtsNs_, std::nullopt});
    }
    recording_.state = OutputState::Starting;
    recording_.activeId = recordingId;
    recording_.startedPtsNs = programPtsNs_;
  } else {
    if (recording_.state == OutputState::Stopped) {
      return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::InvalidState, "Recording already stopped", rev_, programPtsNs_, std::nullopt});
    }
    recording_.state = OutputState::Stopping;
  }

  ++rev_;
  ++eventSeq_;
  return StoreAndReturn(hdr.cmdId, sig, CommandResult{true, ErrorCode::None, "Applied", rev_, programPtsNs_, std::nullopt});
}

CommandResult SessionController::SetStreaming(
    const CommandHeader& hdr,
    bool enabled,
    const std::string& destinationId) {
  std::lock_guard<std::mutex> lock(mutex_);
  RefreshTransitionLocked();

  const std::string sig = "SetStreaming:" + std::string(enabled ? "1" : "0") + ":" + destinationId;
  if (auto early = ValidateHeaderAndCache(hdr, sig)) {
    return *early;
  }

  if (enabled) {
    if (destinationId.empty()) {
      return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::InvalidArg, "destinationId cannot be empty", rev_, programPtsNs_, std::nullopt});
    }
    if (streaming_.state == OutputState::Starting || streaming_.state == OutputState::Running) {
      return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::Busy, "Streaming already active", rev_, programPtsNs_, std::nullopt});
    }
    streaming_.state = OutputState::Starting;
    streaming_.activeId = destinationId;
    streaming_.startedPtsNs = programPtsNs_;
  } else {
    if (streaming_.state == OutputState::Stopped) {
      return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::InvalidState, "Streaming already stopped", rev_, programPtsNs_, std::nullopt});
    }
    streaming_.state = OutputState::Stopping;
  }

  ++rev_;
  ++eventSeq_;
  return StoreAndReturn(hdr.cmdId, sig, CommandResult{true, ErrorCode::None, "Applied", rev_, programPtsNs_, std::nullopt});
}

bool SessionController::ConfirmOutputState(bool isRecording, OutputState newState) {
  std::lock_guard<std::mutex> lock(mutex_);
  OutputStatus& target = isRecording ? recording_ : streaming_;
  target.state = newState;
  if (newState == OutputState::Running && target.startedPtsNs == 0) {
    target.startedPtsNs = programPtsNs_;
  }
  ++eventSeq_;
  return true;
}

CommandResult SessionController::AddMark(
    const CommandHeader& hdr,
    const std::string& markId,
    const std::string& title) {
  std::lock_guard<std::mutex> lock(mutex_);
  RefreshTransitionLocked();

  const std::string sig = "AddMark:" + markId + ":" + title;
  if (auto early = ValidateHeaderAndCache(hdr, sig)) {
    return *early;
  }

  if (!IsValidUuid(markId)) {
    return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::InvalidArg, "markId must be a valid UUID", rev_, programPtsNs_, std::nullopt});
  }
  if (title.empty() || title.size() > 160) {
    return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::InvalidArg, "title must be 1..160 bytes", rev_, programPtsNs_, std::nullopt});
  }
  if (recording_.state != OutputState::Running) {
    return StoreAndReturn(hdr.cmdId, sig, CommandResult{false, ErrorCode::InvalidState, "Marks require confirmed RUNNING recording", rev_, programPtsNs_, std::nullopt});
  }

  const std::uint64_t relNs = programPtsNs_ >= recording_.startedPtsNs
      ? (programPtsNs_ - recording_.startedPtsNs)
      : 0;
  const std::int64_t atMs = static_cast<std::int64_t>(relNs / 1'000'000ULL);
  HighlightMark mark{markId, atMs, title, programPtsNs_};
  marks_.push_back(mark);

  ++rev_;
  ++eventSeq_;
  return StoreAndReturn(hdr.cmdId, sig, CommandResult{true, ErrorCode::None, "Applied", rev_, programPtsNs_, mark});
}

SessionSnapshot SessionController::GetSnapshot() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return SessionSnapshot{
      kContractVersion,
      sessionId_,
      rev_,
      eventSeq_,
      programPtsNs_,
      programSourceId_,
      previewSourceId_,
      transitionActive_,
      sources_,
      audio_,
      overlays_,
      recording_,
      streaming_,
      marks_,
  };
}

} // namespace lvmix::session
