#!/usr/bin/env python3
"""Gemini TTS で音声案内の素材を生成し、main/audio/*.pcm を作る。

  export GEMINI_API_KEY=...   # Google AI Studio の API キー
  python3 tools/gen_voice.py [--voice Kore] [--only ja_1 en_level5 ...] [--force]

- 数字 0-9 と電波強度 5 段階を日本語・英語で生成する(計30本)。
- 受信した WAV は tools/voice_wav/ に保存し、あれば API を呼ばずに再利用する。
- main/audio/*.pcm がマスター。生成のたびに声は少し変わる。
標準ライブラリのみ使用。出力は 16kHz/16bit/mono/RAW。"""
import argparse
import array
import base64
import io
import json
import os
import pathlib
import sys
import time
import urllib.error
import urllib.request
import wave

ENDPOINT = "https://generativelanguage.googleapis.com/v1beta/interactions"
SAMPLE_RATE = 16000
MAX_ATTEMPTS = 4
RETRY_SECONDS = 40  # 上限は1分あたりの回数(Tier 1 で 10 回)
ROOT = pathlib.Path(__file__).resolve().parent.parent

# 声質を揃えるため、全素材で同じスタイルを使う。
STYLE = "calm, clear and concise, like a friendly automated announcement"

DIGITS = {
    "ja": ["ゼロ", "いち", "に", "さん", "よん", "ご", "ろく", "なな", "はち", "きゅう"],
    "en": ["Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine"],
}
LEVELS = {
    "ja": ["非常に弱い", "弱い", "普通", "強い", "非常に強い"],
    "en": ["Very weak", "Weak", "Moderate", "Strong", "Strongest"],
}
LINES = {}
for lang, end in (("ja", "。"), ("en", ".")):
    LINES.update({f"{lang}_{i}": t + end for i, t in enumerate(DIGITS[lang])})
    LINES.update({f"{lang}_level{i}": t + end for i, t in enumerate(LEVELS[lang], 1)})


def synthesize(model, voice, text):
    # sample_rate を指定すると API が 400 を返すため、受信後に変換する。
    body = {
        "model": model,
        "input": [{"type": "user_input", "content": [{
            "type": "text", "text": text,
            "annotations": [{"type": "speech_metadata", "style": STYLE}]}]}],
        "response_format": {"type": "audio", "mime_type": "audio/wav"},
        "generation_config": {"speech_config": [{"voice": voice}]},
    }
    request = urllib.request.Request(
        ENDPOINT, data=json.dumps(body).encode(), method="POST",
        headers={"x-goog-api-key": os.environ["GEMINI_API_KEY"],
                 "Content-Type": "application/json"})
    for attempt in range(MAX_ATTEMPTS):
        try:
            with urllib.request.urlopen(request, timeout=120) as response:
                result = json.load(response)
            break
        except urllib.error.HTTPError as e:
            message = e.read().decode(errors="replace")
            if e.code != 429 or attempt == MAX_ATTEMPTS - 1:
                sys.exit(f"HTTP {e.code}: {message}")
            print(f"  利用上限に達したため {RETRY_SECONDS} 秒待ちます", flush=True)
            time.sleep(RETRY_SECONDS)
    for step in result.get("steps", []):
        for content in step.get("content", []):
            if content.get("type") == "audio" and content.get("data"):
                return base64.b64decode(content["data"])
    sys.exit("音声データがレスポンスに含まれていません: " + json.dumps(result)[:500])


def to_samples(wav_bytes):
    """WAV → 16kHz の -1.0〜1.0 のサンプル列(線形補間)"""
    with wave.open(io.BytesIO(wav_bytes)) as w:
        if w.getsampwidth() != 2 or w.getnchannels() != 1:
            sys.exit("16bit mono の WAV のみ対応しています")
        rate = w.getframerate()
        data = array.array("h")
        data.frombytes(w.readframes(w.getnframes()))
    if sys.byteorder == "big":
        data.byteswap()
    source = [x / 32768 for x in data]
    out = []
    for i in range(int(len(source) * SAMPLE_RATE / rate)):
        position = i * rate / SAMPLE_RATE
        j = int(position)
        following = source[min(j + 1, len(source) - 1)]
        out.append(source[j] + (following - source[j]) * (position - j))
    return out


def trim_and_normalize(samples, peak=0.9, threshold=0.01):
    loud = [i for i, x in enumerate(samples) if abs(x) > threshold]
    if not loud:
        sys.exit("無音の音声が返されました。--only で再生成してください")
    start = max(0, loud[0] - int(SAMPLE_RATE * 0.02))
    samples = samples[start:loud[-1] + int(SAMPLE_RATE * 0.12)]
    gain = peak / max(abs(x) for x in samples)
    return [x * gain for x in samples]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--model", default="gemini-3.8-flash-tts")
    parser.add_argument("--voice", default="Kore")
    parser.add_argument("--out", type=pathlib.Path, default=ROOT / "main" / "audio")
    parser.add_argument("--cache", type=pathlib.Path, default=ROOT / "tools" / "voice_wav")
    parser.add_argument("--only", nargs="+", choices=list(LINES), metavar="NAME",
                        help="指定した素材だけ再生成する")
    parser.add_argument("--force", action="store_true", help="すべて再生成する")
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    args.cache.mkdir(parents=True, exist_ok=True)

    total = 0
    for name in args.only or LINES:
        cached = args.cache / f"{name}.wav"
        if args.force or args.only or not cached.exists():
            if not os.environ.get("GEMINI_API_KEY"):
                sys.exit("環境変数 GEMINI_API_KEY を設定してください")
            print(f"generating {name}: {LINES[name]}")
            cached.write_bytes(synthesize(args.model, args.voice, LINES[name]))
        samples = trim_and_normalize(to_samples(cached.read_bytes()))
        pcm = array.array("h", (int(max(-1, min(1, x)) * 32767) for x in samples))
        if sys.byteorder == "big":
            pcm.byteswap()
        (args.out / f"{name}.pcm").write_bytes(pcm.tobytes())
        total += len(pcm) * 2
        print(f"{name}.pcm: {len(pcm) / SAMPLE_RATE:.2f}s")
    print(f"total: {total / 1024:.0f} KB")


if __name__ == "__main__":
    main()
