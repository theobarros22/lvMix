"""
Teste de integração do Marco C1 (Fast Clipper — Marcação e Importação).

Cobre o critério de aceite descrito em docs/design/mesa-e-cortes.md:
- Vídeo de 60 s com contador e áudio a 48 kHz.
- Três marcas em 1 s, 32 s e 59 s.
- Importação, edição do 2º candidato, fechamento/reabertura do banco e reimportação idempotente.
- Rejeição de arquivo trocado (SHA-256 divergente), ID conflitante e marca fora da duração.
"""

from __future__ import annotations

import json
import subprocess
import tempfile
import unittest
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "workers" / "clipper"))

from manifest_importer import (  # noqa: E402
    ClipCandidateStore,
    ManifestConflictError,
    ManifestValidationError,
    compute_file_sha256,
)


def create_synthetic_60s_video(out_path: Path) -> None:
    cmd = [
        "ffmpeg",
        "-y",
        "-f",
        "lavfi",
        "-i",
        "color=c=#162431:s=640x360:r=30:d=60",
        "-f",
        "lavfi",
        "-i",
        "sine=frequency=880:sample_rate=48000:d=60",
        "-c:v",
        "libx264",
        "-preset",
        "ultrafast",
        "-pix_fmt",
        "yuv420p",
        "-c:a",
        "aac",
        "-ar",
        "48000",
        "-ac",
        "2",
        str(out_path),
    ]
    subprocess.run(cmd, capture_output=True, text=True, check=True)


class TestFastClipperC1(unittest.TestCase):
    def test_three_marks_idempotent_reimport_and_rejections(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            tmp_dir = Path(tmp)
            video_path = tmp_dir / "master_60s.mp4"
            create_synthetic_60s_video(video_path)
            master_sha = compute_file_sha256(video_path)

            rec_id = "830300e4-e0ff-4e74-8528-aa00961e877e"
            marks = [
                {"id": "11111111-1111-4111-8111-111111111111", "atMs": 1000, "title": "Abertura"},
                {"id": "8a2785d9-2c78-466b-b6dd-c3fa6a3bbb59", "atMs": 32000, "title": "Por que começamos o podcast"},
                {"id": "33333333-3333-4333-8333-333333333333", "atMs": 59000, "title": "Encerramento"},
            ]
            manifest_path = tmp_dir / "delivery-manifest.json"
            manifest_path.write_text(
                json.dumps({"version": 1, "recordingId": rec_id, "sha256": master_sha, "marks": marks}),
                encoding="utf-8",
            )

            db_path = tmp_dir / "lvmix_clips.db"
            store = ClipCandidateStore(db_path)
            cands = store.import_manifest(manifest_path, video_path, authorization_ref="producao-piloto-01")
            self.assertEqual(len(cands), 3)
            self.assertEqual(cands[0]["start_ms"], 0)
            self.assertEqual(cands[0]["end_ms"], 21000)
            self.assertEqual(cands[1]["start_ms"], 17000)
            self.assertEqual(cands[1]["end_ms"], 52000)
            self.assertEqual(cands[2]["start_ms"], 44000)
            self.assertEqual(cands[2]["end_ms"], 60000)

            # Edita o 2º candidato e fecha o banco
            store.update_candidate(rec_id, marks[1]["id"], start_ms=20000, end_ms=48000, status="approved")
            store.close()

            # Reabre e reimporta o mesmo manifesto -> deve preservar 3 candidatos e os limites editados
            store2 = ClipCandidateStore(db_path)
            cands2 = store2.import_manifest(manifest_path, video_path, authorization_ref="producao-piloto-01")
            self.assertEqual(len(cands2), 3)
            self.assertEqual(cands2[1]["start_ms"], 20000)
            self.assertEqual(cands2[1]["end_ms"], 48000)
            self.assertEqual(cands2[1]["status"], "approved")

            # Rejeita ID conflitante (mesmo markId com título alterado)
            conflict_manifest = tmp_dir / "conflict.json"
            bad_marks = [dict(m) for m in marks]
            bad_marks[1]["title"] = "Título adulterado"
            conflict_manifest.write_text(
                json.dumps({"version": 1, "recordingId": rec_id, "sha256": master_sha, "marks": bad_marks}),
                encoding="utf-8",
            )
            with self.assertRaises(ManifestConflictError):
                store2.import_manifest(conflict_manifest, video_path, authorization_ref="producao-piloto-01")

            # Rejeita arquivo trocado (SHA-256 divergente)
            swapped_video = tmp_dir / "swapped.mp4"
            swapped_video.write_bytes(video_path.read_bytes() + b"\x00")
            with self.assertRaises(ManifestConflictError):
                store2.import_manifest(manifest_path, swapped_video, authorization_ref="producao-piloto-01")

            # Rejeita marca fora da duração (> 60000 ms)
            oob_manifest = tmp_dir / "oob.json"
            oob_manifest.write_text(
                json.dumps(
                    {
                        "version": 1,
                        "recordingId": "99999999-9999-4999-8999-999999999999",
                        "sha256": master_sha,
                        "marks": [
                            {"id": "44444444-4444-4444-8444-444444444444", "atMs": 65000, "title": "Fora do arquivo"}
                        ],
                    }
                ),
                encoding="utf-8",
            )
            with self.assertRaises(ManifestValidationError):
                store2.import_manifest(oob_manifest, video_path, authorization_ref="producao-piloto-01")

            store2.close()


if __name__ == "__main__":
    unittest.main()
