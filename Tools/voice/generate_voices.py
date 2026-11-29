"""Speaks every dialogue line of the game with Qwen3-TTS.

Reads Content/Data/Dialogue/*.json, picks a voice per speaker from cast.json and
writes one WAV per line to Art/Audio/VO/<dialogue id>_<line number>.wav plus a
manifest. Lines whose text and voice have not changed are skipped, so the
script can be run again after every script edit.

Run it with the Python of a Qwen3-TTS environment (see Tools/GenerateVoices.ps1):

    python Tools/voice/generate_voices.py --model <path or hub id of a CustomVoice model>

Nothing can listen to the result here, so every line passes a plausibility
check instead (length against word count, loudness). Lines that fail are
generated again with another seed; lines that still fail are flagged in the
manifest and printed at the end.
"""

import argparse
import hashlib
import json
import sys
from pathlib import Path

import numpy as np
import soundfile as sf
import torch
from qwen_tts import Qwen3TTSModel

ROOT = Path(__file__).resolve().parents[2]
DIALOGUE_DIR = ROOT / "Content" / "Data" / "Dialogue"
CAST_FILE = Path(__file__).resolve().parent / "cast.json"

TARGET_RMS_DB = -20.0
PEAK_LIMIT_DB = -1.0
MIN_WORDS_PER_SECOND = 1.45
# Lines of a few words carry more pause per word and may be slower.
SHORT_LINE_WORDS = 5
MIN_WORDS_PER_SECOND_SHORT = 0.9
MAX_WORDS_PER_SECOND = 5.5
IDEAL_WORDS_PER_SECOND = 2.6
MAX_ATTEMPTS = 4
# The 12 Hz models produce twelve codec tokens per second of speech.
CODEC_TOKENS_PER_SECOND = 12
# Slowest delivery a line is given room for when its token limit is set.
SLOWEST_WORDS_PER_SECOND = 1.2


def load_lines():
    """Returns every dialogue line as a dict, in file and script order."""
    lines = []
    for path in sorted(DIALOGUE_DIR.glob("*.json")):
        data = json.loads(path.read_text(encoding="utf-8"))
        for dialogue in data.get("dialogues", []):
            for index, line in enumerate(dialogue.get("lines", []), start=1):
                lines.append(
                    {
                        "id": f"{dialogue['id']}_{index:02d}",
                        "dialogue": dialogue["id"],
                        "index": index,
                        "speaker": line.get("speaker", ""),
                        "text": line["text"],
                    }
                )
    return lines


def frame_rms(wave, frame):
    count = max(1, len(wave) // frame)
    usable = wave[: count * frame].reshape(count, -1)
    return np.sqrt(np.mean(usable.astype(np.float64) ** 2, axis=1) + 1e-12)


def clean(wave, sample_rate):
    """Trims silence at both ends, sets a common loudness and adds short fades."""
    wave = np.asarray(wave, dtype=np.float32).reshape(-1)
    frame = max(1, sample_rate // 100)
    levels = frame_rms(wave, frame)
    if levels.max() < 1e-4:
        return wave, 0.0

    loud = np.nonzero(levels > levels.max() * 0.03)[0]
    start = max(0, loud[0] * frame - int(0.03 * sample_rate))
    end = min(len(wave), (loud[-1] + 1) * frame + int(0.12 * sample_rate))
    wave = wave[start:end].copy()

    voiced = frame_rms(wave, frame)
    voiced = voiced[voiced > voiced.max() * 0.1]
    rms = float(np.sqrt(np.mean(voiced**2)))
    if rms < 1e-4:
        return wave, 0.0
    wave *= 10 ** (TARGET_RMS_DB / 20.0) / max(rms, 1e-6)

    peak = float(np.abs(wave).max())
    limit = 10 ** (PEAK_LIMIT_DB / 20.0)
    if peak > limit:
        wave *= limit / peak

    fade_in = min(len(wave), int(0.005 * sample_rate))
    fade_out = min(len(wave), int(0.03 * sample_rate))
    wave[:fade_in] *= np.linspace(0.0, 1.0, fade_in, dtype=np.float32)
    wave[-fade_out:] *= np.linspace(1.0, 0.0, fade_out, dtype=np.float32)
    return wave, rms


def words_per_second(text, wave, sample_rate):
    duration = len(wave) / float(sample_rate)
    return len(text.split()) / duration if duration > 0.0 else 0.0


def rate_is_plausible(text, duration):
    """Speech that is far too slow for its text usually hides a long silence or babble."""
    words = len(text.split())
    if duration < 0.4:
        return False
    slowest = MIN_WORDS_PER_SECOND if words >= SHORT_LINE_WORDS else MIN_WORDS_PER_SECOND_SHORT
    return slowest <= words / duration <= MAX_WORDS_PER_SECOND


def is_plausible(text, wave, sample_rate, rms):
    return rms > 1e-3 and rate_is_plausible(text, len(wave) / float(sample_rate))


def line_hash(line, voice, model_name):
    payload = "|".join([line["text"], line["speaker"], json.dumps(voice, sort_keys=True), model_name])
    return hashlib.sha1(payload.encode("utf-8")).hexdigest()[:16]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--model", required=True, help="Path or hub id of a Qwen3-TTS CustomVoice model.")
    parser.add_argument("--out", default=str(ROOT / "Art" / "Audio" / "VO"))
    parser.add_argument("--only", default="", help="Only lines whose id starts with this text.")
    parser.add_argument("--force", action="store_true", help="Generate every line again.")
    parser.add_argument("--seed", type=int, default=1000)
    parser.add_argument("--device", default="cuda:0" if torch.cuda.is_available() else "cpu")
    args = parser.parse_args()

    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)
    manifest_path = out_dir / "manifest.json"
    manifest = {}
    if manifest_path.exists():
        manifest = {entry["id"]: entry for entry in json.loads(manifest_path.read_text(encoding="utf-8"))["lines"]}

    cast = json.loads(CAST_FILE.read_text(encoding="utf-8"))
    language = cast.get("language", "English")
    model_name = Path(args.model).name

    def voice_of(speaker):
        return cast["speakers"].get(speaker, cast["default"])

    lines = load_lines()
    todo = []
    for line in lines:
        voice = voice_of(line["speaker"])
        line["voice"] = voice["voice"]
        line["hash"] = line_hash(line, voice, model_name)
        known = manifest.get(line["id"])
        current = (
            known
            and known.get("hash") == line["hash"]
            and (out_dir / f"{line['id']}.wav").exists()
            and rate_is_plausible(line["text"], known.get("duration", 0.0))
        )
        if line["id"].startswith(args.only) and (args.force or not current):
            todo.append(line)

    print(f"{len(lines)} lines in the script, {len(todo)} to generate.")
    if not todo:
        return 0

    dtype = torch.bfloat16 if args.device.startswith("cuda") else torch.float32
    model = Qwen3TTSModel.from_pretrained(args.model, device_map=args.device, dtype=dtype)
    supported = {name.lower() for name in model.get_supported_speakers()}
    missing = sorted({line["voice"] for line in todo if line["voice"].lower() not in supported})
    if missing:
        print(f"Voices not in this model: {missing}. Available: {sorted(supported)}")
        return 2

    def generate(line, seed):
        # One line at a time with a token limit that fits its length. Without
        # the limit a line that misses its end runs on for minutes.
        seconds = len(line["text"].split()) / SLOWEST_WORDS_PER_SECOND + 3.0
        torch.manual_seed(seed)
        waves, sample_rate = model.generate_custom_voice(
            text=line["text"],
            language=language,
            speaker=line["voice"],
            max_new_tokens=int(seconds * CODEC_TOKENS_PER_SECOND),
        )
        return waves[0], sample_rate

    def write_manifest():
        ordered = [manifest[line["id"]] for line in lines if line["id"] in manifest]
        manifest_path.write_text(
            json.dumps({"model": model_name, "language": language, "lines": ordered}, indent=2) + "\n", encoding="utf-8"
        )

    flagged = []
    for number, line in enumerate(todo):
        best = None
        for attempt in range(MAX_ATTEMPTS):
            raw, sample_rate = generate(line, args.seed + number * 31 + attempt * 7919)
            wave, rms = clean(raw, sample_rate)
            ok = is_plausible(line["text"], wave, sample_rate, rms)
            distance = abs(words_per_second(line["text"], wave, sample_rate) - IDEAL_WORDS_PER_SECOND)
            if best is None or ok and not best["ok"] or ok == best["ok"] and distance < best["distance"]:
                best = {"wave": wave, "ok": ok, "distance": distance, "attempts": attempt + 1, "rate": sample_rate}
            if ok:
                break

        wave = best["wave"]
        sf.write(out_dir / f"{line['id']}.wav", wave, best["rate"], subtype="PCM_16")
        duration = len(wave) / float(best["rate"])
        manifest[line["id"]] = {
            "id": line["id"],
            "dialogue": line["dialogue"],
            "index": line["index"],
            "speaker": line["speaker"],
            "voice": line["voice"],
            "text": line["text"],
            "duration": round(duration, 3),
            "words_per_second": round(len(line["text"].split()) / duration, 2) if duration else 0.0,
            "attempts": best["attempts"],
            "plausible": bool(best["ok"]),
            "hash": line["hash"],
        }
        write_manifest()
        if not best["ok"]:
            flagged.append(line["id"])
        print(f"{line['id']:28s} {line['voice']:10s} {duration:5.2f} s  {'ok' if best['ok'] else 'CHECK'}", flush=True)

    valid = {line["id"] for line in lines}
    write_manifest()

    stale = sorted(path.name for path in out_dir.glob("*.wav") if path.stem not in valid)
    if stale:
        print(f"WAV files without a line in the script (not removed): {stale}")
    if flagged:
        print(f"Lines that failed the plausibility check: {flagged}")
    print(f"Done. {len(todo)} generated, {len(flagged)} flagged.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
