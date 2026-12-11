#!/usr/bin/env python3
"""
Анализ трека -> массив LightEvent для Arduino.

Использование:
    python analyze.py 0001.mp3 --name TRACK_1
    python analyze.py 0001.mp3 --name TRACK_1 --out track1.h
    python analyze.py 0001.mp3 --name TRACK_1 --sections-at 0,0:32,1:01,1:35

На выходе C-заголовок с массивом событий в PROGMEM.
"""

import argparse
import os
import sys

import numpy as np
import librosa

# --- должно совпадать с прошивкой ---
TICK_MS = 4            # единица измерения dt
MAX_DT = 255           # dt это uint8

EFFECT_BASS = 0        # вспышка по нечётным диодам, param = сила 0..15
EFFECT_NOTE = 1        # нота по чётным, param = (тон 0..11) << 4 | яркость 0..15
EFFECT_PALETTE = 2     # смена гаммы, param = номер секции
EFFECT_FADE = 3        # пустое событие-заполнитель, param = 0

HOP = 512              # шаг анализа в сэмплах
SR = 22050             # частота для анализа, больше не нужно


def q4(x):
    """Привести значение 0..1 к четырём битам 0..15."""
    return int(np.clip(round(float(x) * 15), 0, 15))


def norm(a):
    """Нормировать массив в 0..1 по его собственному максимуму."""
    a = np.asarray(a, dtype=float)
    peak = a.max()
    return a / peak if peak > 0 else a


def parse_times(text):
    """'0,32.5,1:01,1:35' -> [0.0, 32.5, 61.0, 95.0]"""
    out = []
    for part in text.split(","):
        part = part.strip()
        if not part:
            continue
        if ":" in part:
            m, s = part.split(":")
            out.append(int(m) * 60 + float(s))
        else:
            out.append(float(part))
    return sorted(out)


def note_times(mode, subdiv, beats, y_harm, sr, min_gap=0.07):
    """Моменты, в которые опрашивается мелодия.

    beat   — на каждом бите, как было раньше (ноты привязаны к басу)
    grid   — дробление доли: subdiv точек между соседними битами
    onset  — начала звуков в мелодической дорожке, своя неровная сетка
    """
    beats = np.asarray(beats, dtype=float)

    if mode == "beat":
        times = beats

    elif mode == "grid":
        out = []
        for i in range(len(beats) - 1):
            step = (beats[i + 1] - beats[i]) / subdiv
            for k in range(subdiv):
                out.append(beats[i] + k * step)
        out.append(beats[-1])
        times = np.asarray(out, dtype=float)

    else:  # onset
        times = librosa.onset.onset_detect(
            y=y_harm, sr=sr, hop_length=HOP, units="time", backtrack=True
        )
        times = np.asarray(times, dtype=float)

    # выкидываем слишком близкие — глаз всё равно не разделит
    if len(times) == 0:
        return times
    keep = [times[0]]
    for t in times[1:]:
        if t - keep[-1] >= min_gap:
            keep.append(t)
    return np.asarray(keep, dtype=float)


def analyze(path, sections, manual_bounds=None, notes_mode="onset", subdiv=2,
            beat_div=1):
    y, sr = librosa.load(path, sr=SR, mono=True)
    dur = len(y) / sr

    # разделяем удары и тянущиеся звуки
    y_harm, y_perc = librosa.effects.hpss(y)

    # сетка битов ищется по ударной составляющей
    tempo, beats = librosa.beat.beat_track(y=y_perc, sr=sr, hop_length=HOP, units="time")
    tempo = float(np.atleast_1d(tempo)[0])
    if len(beats) < 2:
        sys.exit("биты не найдены — трек слишком тихий или без выраженного ритма")

    # librosa часто ловит долю вдвое мельче настоящей: прореживаем сетку
    if beat_div < 1:
        beat_div = 1
    if beat_div > 1:
        beats = np.asarray(beats, dtype=float)[::beat_div]
        tempo = tempo / beat_div
        if len(beats) < 2:
            sys.exit(f"после прореживания на {beat_div} битов почти не осталось")

    # энергия по обеим дорожкам
    rms_perc = norm(librosa.feature.rms(y=y_perc, hop_length=HOP)[0])
    rms_harm = norm(librosa.feature.rms(y=y_harm, hop_length=HOP)[0])

    # какая нота звучит: 12 классов высоты
    chroma = librosa.feature.chroma_cqt(y=y_harm, sr=sr, hop_length=HOP)

    # границы секций: руками, если заданы, иначе автоматически
    if manual_bounds:
        bound_times = np.array([t for t in manual_bounds if 0 <= t < dur], dtype=float)
        if len(bound_times) == 0 or bound_times[0] > 0:
            bound_times = np.insert(bound_times, 0, 0.0)
    else:
        bounds = librosa.segment.agglomerative(chroma, sections)
        bound_times = librosa.frames_to_time(bounds, sr=sr, hop_length=HOP)

    # кадры, соответствующие битам
    beat_frames = librosa.time_to_frames(beats, sr=sr, hop_length=HOP)
    beat_frames = np.clip(beat_frames, 0, len(rms_perc) - 1)

    events = []  # (время в секундах, effect, param)

    # смена палитры на границах секций
    for i, t in enumerate(bound_times):
        events.append((float(t), EFFECT_PALETTE, i))

    # басы — строго на битах
    for t, f in zip(beats, beat_frames):
        strength = q4(rms_perc[f])
        if strength > 0:
            events.append((float(t), EFFECT_BASS, strength))

    # ноты — на своей сетке, независимо от битов
    notes = note_times(notes_mode, subdiv, beats, y_harm, sr)
    note_frames = librosa.time_to_frames(notes, sr=sr, hop_length=HOP)
    note_frames = np.clip(note_frames, 0, len(rms_harm) - 1)

    for t, f in zip(notes, note_frames):
        if t < 0 or t >= dur:
            continue
        fc = min(f, chroma.shape[1] - 1)
        pitch = int(np.argmax(chroma[:, fc]))
        bright = q4(rms_harm[f])
        if bright > 0:
            events.append((float(t), EFFECT_NOTE, (pitch << 4) | bright))

    events.sort(key=lambda e: e[0])
    return events, tempo, dur, bound_times, beats, notes


def to_deltas(events):
    """Абсолютные времена -> dt в тиках, с разбивкой длинных пауз."""
    out = []
    prev_ms = 0.0

    for t, effect, param in events:
        now_ms = t * 1000.0
        gap = int(round((now_ms - prev_ms) / TICK_MS))

        while gap > MAX_DT:
            out.append((MAX_DT, EFFECT_FADE, 0))
            gap -= MAX_DT

        out.append((max(gap, 0), effect, param))
        prev_ms = now_ms

    return out


def plot(path, out_png, bound_times, beats, dur):
    """Картинка: волна, границы секций, отметки битов."""
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    y, sr = librosa.load(path, sr=SR, mono=True)

    fig, ax = plt.subplots(figsize=(16, 4))
    t = np.arange(len(y)) / sr
    ax.plot(t, y, linewidth=0.3, color="#888")

    for b in beats:
        ax.axvline(b, color="#cccccc", linewidth=0.4, zorder=0)

    for i, b in enumerate(bound_times):
        ax.axvline(b, color="#c0392b", linewidth=2)
        ax.text(b + dur * 0.004, 0.88, f"палитра {i}  {int(b // 60)}:{b % 60:04.1f}",
                color="#c0392b", fontsize=9, fontweight="bold")

    ax.set_xlim(0, dur)
    ax.set_ylim(-1.05, 1.05)
    ax.set_xlabel("секунды")
    ax.set_yticks([])
    ax.set_title(path)
    fig.tight_layout()
    fig.savefig(out_png, dpi=110)
    plt.close(fig)


EFFECT_NAMES = {
    EFFECT_BASS: "EFFECT_BASS",
    EFFECT_NOTE: "EFFECT_NOTE",
    EFFECT_PALETTE: "EFFECT_PALETTE",
    EFFECT_FADE: "EFFECT_FADE",
}


def emit(deltas, name, tempo, dur, sections_n, path):
    lines = []
    lines.append("// сгенерировано analyze.py — руками не править")
    lines.append(f"// источник: {path}")
    lines.append(f"// длительность: {dur:.1f} с, темп: {tempo:.1f} BPM, секций: {sections_n}")
    lines.append(f"// событий: {len(deltas)}, байт во флеше: {len(deltas) * 3}")
    lines.append("")
    lines.append(f"const LightEvent {name}[] PROGMEM = {{")

    for dt, effect, param in deltas:
        lines.append(f"  {{ {dt:3d}, {EFFECT_NAMES[effect]:<14}, {param:3d} }},")

    lines.append("};")
    lines.append("")
    lines.append(f"const uint16_t {name}_LEN = sizeof({name}) / sizeof(LightEvent);")
    return "\n".join(lines) + "\n"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("audio", help="mp3 или wav")
    ap.add_argument("--name", default="TRACK_1", help="имя массива в C")
    ap.add_argument("--sections", type=int, default=4,
                    help="на сколько частей делить автоматически, если --sections-at не задан")
    ap.add_argument("--sections-at",
                    help="границы секций вручную: '0,32.5,1:01,1:35' (секунды или м:сс)")
    ap.add_argument("--out", help="файл для записи, по умолчанию в консоль")
    ap.add_argument("--plot", help="сохранить картинку с волной и границами, например check.png")
    ap.add_argument("--notes", choices=["onset", "grid", "beat"], default="onset",
                    help="откуда брать моменты нот: onset — начала звуков (по умолчанию), "
                         "grid — дробление доли, beat — на битах как раньше")
    ap.add_argument("--subdiv", type=int, default=2,
                    help="для --notes grid: на сколько частей делить долю")
    ap.add_argument("--beat-div", type=int, default=1,
                    help="брать каждый N-й бит: 2 если librosa определила темп вдвое выше")
    args = ap.parse_args()

    manual = parse_times(args.sections_at) if args.sections_at else None
    events, tempo, dur, bounds, beats, notes = analyze(
        args.audio, args.sections, manual, args.notes, args.subdiv, args.beat_div
    )
    deltas = to_deltas(events)
    header = emit(deltas, args.name, tempo, dur, len(bounds), args.audio)

    if args.out:
        with open(args.out, "w", encoding="utf-8") as f:
            f.write(header)
        print(f"записано: {args.out}")
    else:
        print(header)

    if args.plot:
        plot(args.audio, args.plot, bounds, beats, dur)
        print(f"картинка: {args.plot}")

    n_bass = sum(1 for _, e, _ in deltas if e == EFFECT_BASS)
    n_note = sum(1 for _, e, _ in deltas if e == EFFECT_NOTE)
    print(f"темп {tempo:.1f} BPM, {len(deltas)} событий, {len(deltas) * 3} байт",
          file=sys.stderr)
    print(f"басов {n_bass}, нот {n_note} (режим {args.notes})", file=sys.stderr)
    print("границы секций: " + ", ".join(f"{int(t // 60)}:{t % 60:04.1f}" for t in bounds),
          file=sys.stderr)


if __name__ == "__main__":
    main()
    sys.stdout.flush()
    sys.stderr.flush()
    # librosa тянет numba и joblib, их фоновые потоки иногда не завершаются
    # сами и держат процесс. Всё уже записано на диск, так что выходим жёстко.
    os._exit(0)