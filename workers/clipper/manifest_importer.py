"""
Importador transacional do Contrato de Entrega v1 para o Fast Clipper no lvMix (Marco C1).

Responsável por:
- Validar o Manifesto v1 (<= 1 MiB, UUIDs, título 1..160 chars, atMs inteiro dentro da duração).
- Sondar o arquivo mestre com ffprobe e calcular SHA-256 em streaming.
- Persistir candidatos no SQLite com chave única (recording_id, mark_id).
- Garantir reimportação idempotente preservando edições de limites e status de aprovação.
- Rejeitar conflitos de hash, conflitos de conteúdo no mesmo markId e marcas fora da duração.
"""

from __future__ import annotations

import hashlib
import json
import re
import sqlite3
import subprocess
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Dict, List

UUID_RE = re.compile(r"^[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}$")
SHA256_RE = re.compile(r"^[0-9a-fA-F]{64}$")
MAX_MANIFEST_BYTES = 1024 * 1024  # 1 MiB
DEFAULT_PRE_MS = 15_000
DEFAULT_POST_MS = 20_000


class ManifestValidationError(ValueError):
    """Erro de validação estrutural ou de mídia do manifesto."""


class ManifestConflictError(RuntimeError):
    """Erro de conflito em reimportação (hash trocado ou conteúdo divergente para mesmo ID)."""


@dataclass(frozen=True)
class ProbeInfo:
    duration_ms: int
    width: int
    height: int
    has_audio: bool


def compute_file_sha256(file_path: Path, chunk_size: int = 1024 * 1024) -> str:
    h = hashlib.sha256()
    with file_path.open("rb") as f:
        while chunk := f.read(chunk_size):
            h.update(chunk)
    return h.hexdigest()


def probe_video_file(video_path: Path) -> ProbeInfo:
    if not video_path.is_file():
        raise FileNotFoundError(f"Arquivo mestre não encontrado: {video_path}")

    proc = subprocess.run(
        [
            "ffprobe",
            "-v",
            "error",
            "-show_entries",
            "format=duration:stream=codec_type,width,height",
            "-of",
            "json",
            str(video_path),
        ],
        capture_output=True,
        text=True,
    )
    if proc.returncode != 0:
        raise ManifestValidationError(f"ffprobe falhou ao ler {video_path}: {proc.stderr.strip()}")

    data = json.loads(proc.stdout)
    fmt = data.get("format") or {}
    duration_s = float(fmt.get("duration") or 0.0)
    if duration_s <= 0.0:
        raise ManifestValidationError("Duração do vídeo inválida ou zero.")

    width = 0
    height = 0
    has_audio = False
    for stream in data.get("streams") or []:
        if stream.get("codec_type") == "video" and width == 0:
            width = int(stream.get("width") or 0)
            height = int(stream.get("height") or 0)
        elif stream.get("codec_type") == "audio":
            has_audio = True

    if width <= 0 or height <= 0:
        raise ManifestValidationError("Nenhuma trilha de vídeo válida encontrada.")

    return ProbeInfo(
        duration_ms=int(round(duration_s * 1000.0)),
        width=width,
        height=height,
        has_audio=has_audio,
    )


class ClipCandidateStore:
    """Persistência SQLite transacional para gravações e candidatos de corte."""

    def __init__(self, db_path: str | Path) -> None:
        self.db_path = Path(db_path)
        self.db_path.parent.mkdir(parents=True, exist_ok=True)
        self._conn = sqlite3.connect(str(self.db_path))
        self._conn.row_factory = sqlite3.Row
        self._conn.execute("PRAGMA foreign_keys = ON;")
        self._init_schema()

    def _init_schema(self) -> None:
        with self._conn:
            self._conn.executescript(
                """
                CREATE TABLE IF NOT EXISTS recordings (
                    recording_id TEXT PRIMARY KEY,
                    file_path TEXT NOT NULL,
                    sha256 TEXT NOT NULL,
                    authorization_ref TEXT NOT NULL,
                    duration_ms INTEGER NOT NULL,
                    width INTEGER NOT NULL,
                    height INTEGER NOT NULL,
                    has_audio INTEGER NOT NULL,
                    created_at TEXT NOT NULL DEFAULT (datetime('now'))
                );

                CREATE TABLE IF NOT EXISTS clip_candidates (
                    recording_id TEXT NOT NULL,
                    mark_id TEXT NOT NULL,
                    at_ms INTEGER NOT NULL,
                    title TEXT NOT NULL,
                    start_ms INTEGER NOT NULL,
                    end_ms INTEGER NOT NULL,
                    status TEXT NOT NULL DEFAULT 'draft',
                    framing TEXT NOT NULL DEFAULT 'center',
                    updated_at TEXT NOT NULL DEFAULT (datetime('now')),
                    PRIMARY KEY (recording_id, mark_id),
                    FOREIGN KEY (recording_id) REFERENCES recordings(recording_id) ON DELETE CASCADE
                );
                """
            )

    def close(self) -> None:
        self._conn.close()

    def import_manifest(
        self,
        manifest_path: str | Path,
        video_path: str | Path,
        authorization_ref: str,
    ) -> List[Dict[str, Any]]:
        auth = (authorization_ref or "").strip()
        if not auth:
            raise ManifestValidationError("authorization_ref é obrigatório.")

        m_path = Path(manifest_path)
        if not m_path.is_file():
            raise FileNotFoundError(f"Manifesto não encontrado: {m_path}")
        if m_path.stat().st_size > MAX_MANIFEST_BYTES:
            raise ManifestValidationError("Manifesto excede o limite de 1 MiB.")

        raw_text = m_path.read_text(encoding="utf-8")
        manifest = json.loads(raw_text)
        self._validate_manifest_structure(manifest)

        v_path = Path(video_path).resolve()
        probe = probe_video_file(v_path)
        actual_sha256 = compute_file_sha256(v_path).lower()
        declared_sha256 = manifest["sha256"].lower()
        if actual_sha256 != declared_sha256:
            raise ManifestConflictError(
                f"SHA-256 divergente: manifesto={declared_sha256}, arquivo={actual_sha256}"
            )

        rec_id = manifest["recordingId"].lower()
        for mark in manifest["marks"]:
            if mark["atMs"] > probe.duration_ms:
                raise ManifestValidationError(
                    f"Marca {mark['id']} fora da duração do arquivo ({mark['atMs']} ms > {probe.duration_ms} ms)."
                )

        with self._conn:
            existing_rec = self._conn.execute(
                "SELECT sha256 FROM recordings WHERE recording_id = ?",
                (rec_id,),
            ).fetchone()
            if existing_rec is not None:
                if existing_rec["sha256"].lower() != actual_sha256:
                    raise ManifestConflictError(
                        f"Gravação {rec_id} já registrada com outro SHA-256."
                    )
            else:
                self._conn.execute(
                    """
                    INSERT INTO recordings (recording_id, file_path, sha256, authorization_ref, duration_ms, width, height, has_audio)
                    VALUES (?, ?, ?, ?, ?, ?, ?, ?)
                    """,
                    (
                        rec_id,
                        str(v_path),
                        actual_sha256,
                        auth,
                        probe.duration_ms,
                        probe.width,
                        probe.height,
                        1 if probe.has_audio else 0,
                    ),
                )

            for mark in manifest["marks"]:
                mark_id = mark["id"].lower()
                at_ms = int(mark["atMs"])
                title = mark["title"]

                existing_cand = self._conn.execute(
                    "SELECT at_ms, title FROM clip_candidates WHERE recording_id = ? AND mark_id = ?",
                    (rec_id, mark_id),
                ).fetchone()

                if existing_cand is not None:
                    if existing_cand["at_ms"] != at_ms or existing_cand["title"] != title:
                        raise ManifestConflictError(
                            f"Conflito para (recordingId={rec_id}, markId={mark_id}): conteúdo divergente."
                        )
                    # Idempotente: preserva start_ms, end_ms, status e framing já editados!
                    continue

                start_ms = max(0, at_ms - DEFAULT_PRE_MS)
                end_ms = min(probe.duration_ms, at_ms + DEFAULT_POST_MS)
                self._conn.execute(
                    """
                    INSERT INTO clip_candidates (recording_id, mark_id, at_ms, title, start_ms, end_ms)
                    VALUES (?, ?, ?, ?, ?, ?)
                    """,
                    (rec_id, mark_id, at_ms, title, start_ms, end_ms),
                )

        return self.list_candidates(rec_id)

    def list_candidates(self, recording_id: str) -> List[Dict[str, Any]]:
        rows = self._conn.execute(
            """
            SELECT recording_id, mark_id, at_ms, title, start_ms, end_ms, status, framing
            FROM clip_candidates
            WHERE recording_id = ?
            ORDER BY at_ms ASC
            """,
            (recording_id.lower(),),
        ).fetchall()
        return [dict(r) for r in rows]

    def update_candidate(
        self,
        recording_id: str,
        mark_id: str,
        start_ms: int,
        end_ms: int,
        status: str = "review",
        framing: str = "center",
    ) -> None:
        if start_ms < 0 or end_ms <= start_ms:
            raise ManifestValidationError("Intervalo de corte inválido.")
        with self._conn:
            cur = self._conn.execute(
                """
                UPDATE clip_candidates
                SET start_ms = ?, end_ms = ?, status = ?, framing = ?, updated_at = datetime('now')
                WHERE recording_id = ? AND mark_id = ?
                """,
                (start_ms, end_ms, status, framing, recording_id.lower(), mark_id.lower()),
            )
            if cur.rowcount == 0:
                raise KeyError(f"Candidato não encontrado: ({recording_id}, {mark_id})")

    @staticmethod
    def _validate_manifest_structure(manifest: Any) -> None:
        if not isinstance(manifest, dict):
            raise ManifestValidationError("Manifesto deve ser um objeto JSON.")
        if manifest.get("version") != 1:
            raise ManifestValidationError("Versão de manifesto não suportada (esperado: 1).")
        rec_id = manifest.get("recordingId")
        if not isinstance(rec_id, str) or not UUID_RE.match(rec_id):
            raise ManifestValidationError("recordingId deve ser um UUID válido.")
        sha = manifest.get("sha256")
        if not isinstance(sha, str) or not SHA256_RE.match(sha):
            raise ManifestValidationError("sha256 deve ter 64 dígitos hexadecimais.")
        marks = manifest.get("marks")
        if not isinstance(marks, list):
            raise ManifestValidationError("marks deve ser uma lista.")
        for m in marks:
            if not isinstance(m, dict):
                raise ManifestValidationError("Cada marca deve ser um objeto.")
            mid = m.get("id")
            at_ms = m.get("atMs")
            title = m.get("title")
            if not isinstance(mid, str) or not UUID_RE.match(mid):
                raise ManifestValidationError("id da marca deve ser um UUID válido.")
            if isinstance(at_ms, bool) or not isinstance(at_ms, int) or at_ms < 0:
                raise ManifestValidationError("atMs deve ser um inteiro >= 0.")
            if not isinstance(title, str) or not (1 <= len(title) <= 160):
                raise ManifestValidationError("title deve ter entre 1 e 160 caracteres.")
