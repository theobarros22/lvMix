#pragma once

#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace lvmix::session {

inline constexpr int kContractVersion = 1;
inline constexpr double kMinGainDb = -60.0;
inline constexpr double kMaxGainDb = 12.0;
inline constexpr std::uint32_t kDissolveDurationMs = 300;

enum class ErrorCode {
  None,
  UnsupportedVersion,
  InvalidArg,
  UnknownSource,
  StaleRev,
  Busy,
  IdConflict,
  AccessDenied,
  InvalidState
};

enum class TransitionType {
  Cut,
  Dissolve
};

enum class OutputState {
  Stopped,
  Starting,
  Running,
  Retrying,
  Stopping,
  Failed
};

struct SourceState {
  std::string id;
  std::string name;
  std::string kind; // "camera", "screen", "media"
  bool available = true;
};

struct AudioChannelState {
  std::string inputId;
  std::string name;
  double gainDb = 0.0;
  bool muted = false;
};

struct OverlayState {
  std::string id;
  bool visible = false;
};

struct HighlightMark {
  std::string id;
  std::int64_t atMs = 0;
  std::string title;
  std::uint64_t programPtsNs = 0;
};

struct OutputStatus {
  OutputState state = OutputState::Stopped;
  std::string activeId;
  std::uint64_t startedPtsNs = 0;
};

struct SessionSnapshot {
  int version = kContractVersion;
  std::string sessionId;
  std::uint64_t rev = 0;
  std::uint64_t eventSeq = 0;
  std::uint64_t programPtsNs = 0;
  std::string programSourceId;
  std::string previewSourceId;
  bool transitionActive = false;
  std::vector<SourceState> sources;
  std::vector<AudioChannelState> audio;
  std::vector<OverlayState> overlays;
  OutputStatus recording;
  OutputStatus streaming;
  std::vector<HighlightMark> marks;
};

struct CommandResult {
  bool applied = false;
  ErrorCode error = ErrorCode::None;
  std::string message;
  std::uint64_t rev = 0;
  std::uint64_t programPtsNs = 0;
  std::optional<HighlightMark> createdMark;
};

struct CommandHeader {
  int version = kContractVersion;
  std::string sessionId;
  std::string cmdId;
  std::uint64_t expectedRev = 0;
};

/**
 * @brief Controlador serializado e autoritativo da sessão do lvMix (Contrato v1).
 *
 * Mantém estado único da mesa, valida revisões, garante idempotência por cmdId
 * e ancora marcações no relógio monotônico do Programa.
 */
class SessionController {
 public:
  explicit SessionController(
      std::string sessionId,
      std::vector<SourceState> initialSources,
      std::vector<AudioChannelState> initialAudio,
      std::vector<OverlayState> initialOverlays = {});

  /// Atualiza o relógio monotônico do Programa (em nanossegundos) e conclui transições vencidas.
  void AdvanceClockNs(std::uint64_t newPtsNs);

  CommandResult SetPreview(const CommandHeader& hdr, const std::string& sourceId);

  CommandResult Take(
      const CommandHeader& hdr,
      const std::string& sourceId,
      TransitionType transition,
      std::uint32_t durationMs);

  CommandResult SetOverlay(
      const CommandHeader& hdr,
      const std::string& overlayId,
      bool visible);

  /// Ajusta ganho [-60, +12 dB] e mute. Não incrementa rev de configuração visual.
  CommandResult SetAudio(
      const CommandHeader& hdr,
      const std::string& inputId,
      double gainDb,
      bool muted);

  CommandResult SetRecording(
      const CommandHeader& hdr,
      bool enabled,
      const std::string& recordingId);

  CommandResult SetStreaming(
      const CommandHeader& hdr,
      bool enabled,
      const std::string& destinationId);

  /// Confirma transição assíncrona do worker de saída (STARTING -> RUNNING, STOPPING -> STOPPED, etc.).
  bool ConfirmOutputState(bool isRecording, OutputState newState);

  CommandResult AddMark(
      const CommandHeader& hdr,
      const std::string& markId,
      const std::string& title);

  SessionSnapshot GetSnapshot() const;

 private:
  struct CachedCommand {
    std::string signature;
    CommandResult result;
  };

  std::optional<CommandResult> ValidateHeaderAndCache(
      const CommandHeader& hdr,
      const std::string& signature,
      bool checkRev = true);

  CommandResult StoreAndReturn(
      const std::string& cmdId,
      const std::string& signature,
      CommandResult result);

  void RefreshTransitionLocked();
  static bool IsValidUuid(const std::string& value);

  mutable std::mutex mutex_;
  std::string sessionId_;
  std::uint64_t rev_ = 0;
  std::uint64_t eventSeq_ = 0;
  std::uint64_t programPtsNs_ = 0;

  std::string programSourceId_;
  std::string previewSourceId_;
  bool transitionActive_ = false;
  std::uint64_t transitionEndPtsNs_ = 0;

  std::vector<SourceState> sources_;
  std::vector<AudioChannelState> audio_;
  std::vector<OverlayState> overlays_;
  OutputStatus recording_;
  OutputStatus streaming_;
  std::vector<HighlightMark> marks_;

  std::unordered_map<std::string, CachedCommand> idempotencyCache_;
};

const char* ErrorCodeToString(ErrorCode code);

} // namespace lvmix::session
