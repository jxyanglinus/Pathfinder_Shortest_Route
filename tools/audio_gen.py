#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""离线生成《探路者：最短路径》全部音效与氛围音乐。

仅使用 Python 标准库，随机种子固定，重复运行产出完全一致的 16-bit PCM 单声道 44100 Hz WAV。
用法：python tools/audio_gen.py [输出目录，默认为 resources/audio]
"""

import math
import os
import random
import struct
import sys
import wave

SR = 44100
SFX_PEAK = 0.70   # 约 -3 dBFS
BGM_PEAK = 0.25   # 约 -12 dBFS
TAU = math.tau

OUT_ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                        "resources", "audio")


def samples(dur):
    return int(round(dur * SR))


def tone(f0, f1, dur, wave="triangle", attack=0.004, decay=None, duty=0.5,
         vibrato=0.0, seed=1):
    """生成单音色片段：f0→f1 滑音、ADSR 衰减与首尾平滑。"""
    n = samples(dur)
    out = []
    phase = 0.0
    for i in range(n):
        t = i / SR
        u = i / max(1, n - 1)
        f = f0 + (f1 - f0) * u
        if vibrato:
            f *= 1.0 + 0.018 * math.sin(TAU * vibrato * t)
        phase += TAU * f / SR
        cyc = (phase / TAU) % 1.0
        if wave == "sine":
            value = math.sin(phase)
        elif wave == "triangle":
            value = 4.0 * abs(cyc - 0.5) - 1.0
        elif wave == "square":
            value = 1.0 if cyc < duty else -1.0
        else:  # saw
            value = 2.0 * cyc - 1.0
        env = 1.0
        if attack > 0.0 and t < attack:
            env = t / attack
        if decay is not None:
            env *= math.exp(-t / decay)
        remain = dur - t
        if remain < 0.008:
            env *= max(0.0, remain / 0.008)
        out.append(value * env)
    return out


def noise(dur, decay=0.08, lp=0.25, seed=7, attack=0.002):
    """低通噪声：用于脚步、石质撞击、碎裂与风声。"""
    n = samples(dur)
    rng = random.Random(seed)
    value = 0.0
    out = []
    for i in range(n):
        t = i / SR
        white = rng.uniform(-1.0, 1.0)
        value += lp * (white - value)
        env = 1.0
        if attack > 0.0 and t < attack:
            env = t / attack
        if decay is not None:
            env *= math.exp(-t / decay)
        remain = dur - t
        if remain < 0.01:
            env *= max(0.0, remain / 0.01)
        out.append(value * env)
    return out


def mix(total_dur, parts):
    """按 (起始秒, 缓冲, 增益) 混合并裁到 total_dur。"""
    n = samples(total_dur)
    out = [0.0] * n
    for start, buf, gain in parts:
        off = samples(start)
        for i, v in enumerate(buf):
            j = off + i
            if 0 <= j < n:
                out[j] += v * gain
    return out


def finalize(buf, peak=SFX_PEAK, fade_in=0.003, fade_out=0.006):
    """峰值归一化并加首尾淡入淡出，保证无爆音与直流偏移。"""
    if not buf:
        return [0.0]
    mean = sum(buf) / len(buf)
    if abs(mean) > 1e-12:
        buf = [x - mean for x in buf]
    top = max(abs(x) for x in buf)
    if top < 1e-9:
        return [0.0] * len(buf)
    scale = peak / top
    out = [x * scale for x in buf]
    n = len(out)
    n_in = min(samples(fade_in), n // 2)
    n_out = min(samples(fade_out), n // 2)
    for i in range(n_in):
        out[i] *= i / max(1, n_in)
    for i in range(n_out):
        out[n - 1 - i] *= i / max(1, n_out)
    return out


def write_wav(path, buf):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        frames = bytearray()
        for x in buf:
            v = int(round(max(-1.0, min(1.0, x)) * 32767.0))
            frames += struct.pack("<h", v)
        w.writeframes(bytes(frames))


def seq_notes(notes, wave="triangle", attack=0.004, decay=None, gap=0.0):
    """按 (freq, dur, gain) 顺序拼接旋律音符。"""
    total = sum(d + gap for _, d, _ in notes) - gap
    parts = []
    pos = 0.0
    for freq, dur, gain in notes:
        parts.append((pos, tone(freq, freq, dur, wave, attack, decay), gain))
        pos += dur + gap
    return mix(total, parts)


def arp(freqs, note_dur, wave="triangle", decay=0.12, gain=1.0):
    notes = [(f, note_dur, gain) for f in freqs]
    return seq_notes(notes, wave, 0.003, decay, 0.0)


# ---------------------------------------------------------------------------
# 单个音效合成
# ---------------------------------------------------------------------------

def sfx_ui_move():
    return finalize(tone(880, 1040, 0.055, "triangle", 0.002, 0.03))


def sfx_ui_confirm():
    parts = [
        (0.0, tone(660, 660, 0.055, "square", 0.002, 0.035, duty=0.35), 0.6),
        (0.045, tone(990, 990, 0.075, "triangle", 0.002, 0.055), 0.9),
    ]
    return finalize(mix(0.12, parts))


def sfx_ui_back():
    parts = [
        (0.0, tone(620, 520, 0.06, "triangle", 0.002, 0.04), 0.8),
        (0.05, tone(440, 360, 0.065, "triangle", 0.002, 0.04), 0.6),
    ]
    return finalize(mix(0.115, parts))


def sfx_ui_deny():
    parts = [
        (0.0, tone(190, 150, 0.075, "square", 0.003, 0.05, duty=0.4), 0.5),
        (0.065, tone(170, 130, 0.075, "triangle", 0.003, 0.05), 0.7),
    ]
    return finalize(mix(0.145, parts))


def sfx_level_start():
    return finalize(arp([392.0, 523.25, 659.25], 0.06, "triangle", 0.09))


def sfx_menu_toggle():
    parts = [
        (0.0, noise(0.05, 0.012, 0.25, seed=11), 0.35),
        (0.0, tone(520, 580, 0.11, "triangle", 0.003, 0.07), 0.9),
    ]
    return finalize(mix(0.125, parts))


def sfx_step(pitch):
    parts = [
        (0.0, noise(0.045, 0.01, 0.12, seed=int(pitch)), 0.45),
        (0.0, tone(pitch, pitch * 0.82, 0.065, "triangle", 0.003, 0.035), 0.8),
    ]
    return finalize(mix(0.07, parts))


def sfx_wall_bump():
    parts = [
        (0.0, noise(0.07, 0.02, 0.06, seed=21), 0.8),
        (0.0, tone(85, 60, 0.075, "triangle", 0.002, 0.04), 0.9),
    ]
    return finalize(mix(0.085, parts))


def sfx_coin():
    parts = [
        (0.0, tone(1318.5, 1318.5, 0.045, "square", 0.002, 0.025, duty=0.3), 0.35),
        (0.04, tone(1760.0, 1760.0, 0.095, "triangle", 0.002, 0.06), 0.95),
    ]
    return finalize(mix(0.14, parts))


def sfx_magnet_pull():
    parts = [
        (0.0, tone(280, 760, 0.17, "triangle", 0.008, 0.105, vibrato=18.0), 0.9),
        (0.04, tone(560, 1520, 0.145, "sine", 0.01, 0.095), 0.35),
    ]
    return finalize(mix(0.195, parts))


def sfx_backpack_open():
    parts = [
        (0.0, noise(0.13, 0.07, 0.3, seed=31, attack=0.02), 0.35),
        (0.0, tone(290, 560, 0.13, "triangle", 0.012, 0.09), 0.9),
    ]
    return finalize(mix(0.14, parts))


def sfx_backpack_close():
    parts = [
        (0.0, noise(0.1, 0.05, 0.3, seed=32, attack=0.015), 0.3),
        (0.0, tone(520, 270, 0.11, "triangle", 0.01, 0.075), 0.85),
    ]
    return finalize(mix(0.12, parts))


def sfx_item_pickup():
    return finalize(arp([659.25, 987.77], 0.075, "triangle", 0.085))


def sfx_item_drop():
    parts = [
        (0.0, noise(0.08, 0.02, 0.1, seed=41), 0.45),
        (0.0, tone(320, 210, 0.13, "triangle", 0.003, 0.08), 0.85),
    ]
    return finalize(mix(0.145, parts))


def sfx_magnet_use():
    parts = [
        (0.0, tone(420, 920, 0.2, "saw", 0.006, 0.14, vibrato=22.0), 0.55),
        (0.0, tone(630, 1380, 0.2, "triangle", 0.006, 0.15), 0.75),
    ]
    return finalize(mix(0.225, parts))


def sfx_lamp_use():
    parts = [
        (0.0, noise(0.38, 0.18, 0.32, seed=51, attack=0.04), 0.32),
        (0.0, tone(392.0, 392.0, 0.36, "sine", 0.025, 0.24), 0.7),
        (0.02, tone(587.33, 587.33, 0.34, "triangle", 0.03, 0.22), 0.5),
        (0.06, tone(783.99, 783.99, 0.3, "sine", 0.04, 0.19), 0.35),
    ]
    return finalize(mix(0.4, parts))


def sfx_portal_charge():
    parts = [
        (0.0, tone(240, 720, 0.25, "triangle", 0.015, 0.2, vibrato=16.0), 0.8),
        (0.02, tone(480, 1440, 0.22, "sine", 0.02, 0.16), 0.4),
    ]
    return finalize(mix(0.265, parts))


def sfx_portal_enter():
    parts = [
        (0.0, noise(0.34, 0.18, 0.2, seed=61, attack=0.03), 0.3),
        (0.0, tone(680, 180, 0.33, "triangle", 0.012, 0.22, vibrato=10.0), 0.85),
        (0.03, tone(1020, 300, 0.27, "sine", 0.02, 0.18), 0.35),
    ]
    return finalize(mix(0.36, parts))


def sfx_portal_arrive():
    parts = [
        (0.0, noise(0.32, 0.16, 0.25, seed=62, attack=0.03), 0.25),
        (0.0, tone(220, 760, 0.3, "triangle", 0.012, 0.22, vibrato=10.0), 0.85),
        (0.16, tone(1174.66, 1174.66, 0.16, "sine", 0.01, 0.12), 0.45),
    ]
    return finalize(mix(0.36, parts))


def sfx_portal_cancel():
    parts = [
        (0.0, tone(620, 360, 0.1, "triangle", 0.003, 0.07), 0.8),
        (0.06, noise(0.06, 0.02, 0.2, seed=63), 0.25),
    ]
    return finalize(mix(0.125, parts))


def sfx_transition():
    parts = [
        (0.0, noise(0.36, 0.25, 0.12, seed=71, attack=0.09), 0.5),
        (0.0, tone(196.0, 130.81, 0.36, "sine", 0.06, 0.28), 0.75),
    ]
    return finalize(mix(0.38, parts))


def sfx_key_pickup():
    parts = [
        (0.0, tone(880.0, 880.0, 0.09, "triangle", 0.003, 0.06), 0.7),
        (0.07, tone(1174.66, 1174.66, 0.1, "triangle", 0.003, 0.07), 0.8),
        (0.14, tone(1567.98, 1567.98, 0.15, "sine", 0.004, 0.1), 0.95),
        (0.14, tone(1567.98, 1567.98, 0.15, "triangle", 0.004, 0.1), 0.35),
    ]
    return finalize(mix(0.3, parts))


def sfx_door_unlock():
    parts = [
        (0.0, noise(0.35, 0.22, 0.07, seed=81, attack=0.02), 0.55),
        (0.0, tone(146.83, 110.0, 0.34, "triangle", 0.015, 0.23), 0.7),
        (0.1, tone(659.25, 659.25, 0.12, "triangle", 0.005, 0.08), 0.45),
        (0.2, tone(987.77, 987.77, 0.16, "sine", 0.005, 0.11), 0.6),
        (0.2, tone(1318.51, 1318.51, 0.14, "sine", 0.005, 0.1), 0.25),
    ]
    return finalize(mix(0.4, parts))


def sfx_door_bump():
    parts = [
        (0.0, noise(0.1, 0.03, 0.06, seed=82), 0.7),
        (0.0, tone(110, 82, 0.13, "square", 0.003, 0.07, duty=0.45), 0.45),
        (0.0, tone(160, 120, 0.14, "triangle", 0.003, 0.09), 0.85),
    ]
    return finalize(mix(0.22, parts))


def sfx_boulder_push():
    parts = [
        (0.0, noise(0.16, 0.11, 0.045, seed=91, attack=0.02), 0.6),
        (0.0, tone(96, 76, 0.16, "triangle", 0.004, 0.1), 0.85),
    ]
    return finalize(mix(0.17, parts))


def sfx_boulder_break():
    parts = [
        (0.0, noise(0.23, 0.11, 0.16, seed=92), 0.8),
        (0.0, tone(120, 52, 0.23, "triangle", 0.003, 0.14), 0.9),
        (0.05, noise(0.16, 0.06, 0.32, seed=93), 0.4),
    ]
    return finalize(mix(0.24, parts))


def sfx_fail_thorn():
    parts = [
        (0.0, noise(0.12, 0.035, 0.35, seed=101), 0.85),
        (0.0, tone(440, 190, 0.28, "square", 0.003, 0.15, duty=0.35), 0.45),
        (0.03, tone(330, 110, 0.3, "triangle", 0.004, 0.18), 0.9),
    ]
    return finalize(mix(0.33, parts))


def sfx_fail_step_limit():
    parts = [
        (0.0, noise(0.58, 0.32, 0.08, seed=102, attack=0.03), 0.42),
        (0.0, tone(220, 98, 0.58, "triangle", 0.015, 0.38), 0.85),
        (0.04, tone(164.81, 82.41, 0.54, "saw", 0.02, 0.35), 0.35),
        (0.18, tone(130.81, 65.41, 0.4, "sine", 0.03, 0.26), 0.45),
    ]
    return finalize(mix(0.6, parts))


def sfx_clear():
    parts = [
        (0.0, arp([523.25, 659.25, 783.99, 1046.5], 0.14, "triangle", 0.16), 0.95),
        (0.5, tone(1046.5, 1046.5, 0.36, "sine", 0.01, 0.22), 0.8),
        (0.5, tone(783.99, 783.99, 0.36, "triangle", 0.01, 0.22), 0.45),
        (0.05, noise(0.75, 0.5, 0.1, seed=111, attack=0.05), 0.12),
    ]
    return finalize(mix(0.9, parts))


def sfx_restart():
    parts = [
        (0.0, noise(0.16, 0.08, 0.18, seed=121, attack=0.015), 0.35),
        (0.0, tone(540, 360, 0.09, "triangle", 0.003, 0.06), 0.75),
        (0.08, tone(360, 540, 0.08, "triangle", 0.003, 0.05), 0.65),
    ]
    return finalize(mix(0.175, parts))


def sfx_error():
    parts = [
        (0.0, tone(220, 110, 0.24, "square", 0.005, 0.14, duty=0.4), 0.55),
        (0.0, tone(146.83, 98, 0.24, "triangle", 0.005, 0.18), 0.8),
        (0.0, noise(0.22, 0.1, 0.1, seed=131), 0.25),
    ]
    return finalize(mix(0.25, parts))


# ---------------------------------------------------------------------------
# 氛围音乐（20 秒无缝循环）
# ---------------------------------------------------------------------------

def make_bgm_ambient():
    dur = 20.0
    n = samples(dur)
    out = [0.0] * n

    # 所有振荡器频率取整数周期（f * dur 为整数），保证循环点相位连续
    def fit(freq):
        return round(freq * dur) / dur

    def add_pad(freq, gain, phase, lfo_cycles, lfo_depth=0.35):
        f = fit(freq)
        for i in range(n):
            t = i / SR
            swell = 0.5 - 0.5 * math.cos(TAU * t / dur)
            lfo = 1.0 - lfo_depth + lfo_depth * (0.5 + 0.5 * math.sin(
                TAU * lfo_cycles * t / dur + phase))
            value = math.sin(TAU * f * t + phase) + 0.28 * math.sin(
                TAU * (f * 2.0) * t + phase * 0.7)
            out[i] += value * gain * swell * lfo

    # 低沉持续的遗迹 pad 叠层
    add_pad(110.0, 0.18, 0.0, 2)
    add_pad(164.81, 0.14, 1.3, 3)
    add_pad(220.0, 0.10, 2.1, 2)
    add_pad(329.63, 0.07, 0.5, 4)
    add_pad(440.0, 0.05, 1.7, 3)

    # 稀疏的柔和钟琴点缀，全部在循环结束前衰减完毕
    bells = [
        (2.0, 523.25), (5.5, 659.25), (9.0, 587.33), (12.5, 783.99),
        (15.0, 659.25), (17.2, 523.25),
    ]
    for start, freq in bells:
        note = tone(freq, freq, 1.4, "sine", 0.02, 0.45)
        off = samples(start)
        for i, v in enumerate(note):
            if off + i < n:
                out[off + i] += v * 0.16
                if i < samples(0.4):
                    # 高八度轻泛音
                    pass
        shimmer = tone(freq * 2.0, freq * 2.0, 0.7, "triangle", 0.01, 0.18)
        for i, v in enumerate(shimmer):
            if off + i < n:
                out[off + i] += v * 0.045

    # 缓慢的呼吸脉冲低音，每 5 秒一次
    for k in range(4):
        start = k * 5.0 + 0.4
        pulse = tone(110.0, 98.0, 0.9, "triangle", 0.12, 0.5)
        off = samples(start)
        for i, v in enumerate(pulse):
            if off + i < n:
                out[off + i] += v * 0.075

    return finalize(out, BGM_PEAK, fade_in=0.0, fade_out=0.006)


# ---------------------------------------------------------------------------
# 资源表与自检
# ---------------------------------------------------------------------------

SFX_TABLE = {
    "sfx_ui_move.wav": (sfx_ui_move, (0.05, 0.18)),
    "sfx_ui_confirm.wav": (sfx_ui_confirm, (0.05, 0.18)),
    "sfx_ui_back.wav": (sfx_ui_back, (0.05, 0.18)),
    "sfx_ui_deny.wav": (sfx_ui_deny, (0.05, 0.18)),
    "sfx_level_start.wav": (sfx_level_start, (0.05, 0.18)),
    "sfx_menu_toggle.wav": (sfx_menu_toggle, (0.05, 0.18)),
    "sfx_step_1.wav": (lambda: sfx_step(165.0), (0.05, 0.2)),
    "sfx_step_2.wav": (lambda: sfx_step(148.0), (0.05, 0.2)),
    "sfx_wall_bump.wav": (sfx_wall_bump, (0.05, 0.2)),
    "sfx_coin.wav": (sfx_coin, (0.05, 0.2)),
    "sfx_magnet_pull.wav": (sfx_magnet_pull, (0.05, 0.2)),
    "sfx_backpack_open.wav": (sfx_backpack_open, (0.1, 0.4)),
    "sfx_backpack_close.wav": (sfx_backpack_close, (0.1, 0.4)),
    "sfx_item_pickup.wav": (sfx_item_pickup, (0.1, 0.4)),
    "sfx_item_drop.wav": (sfx_item_drop, (0.1, 0.4)),
    "sfx_magnet_use.wav": (sfx_magnet_use, (0.1, 0.4)),
    "sfx_lamp_use.wav": (sfx_lamp_use, (0.1, 0.4)),
    "sfx_portal_charge.wav": (sfx_portal_charge, (0.1, 0.5)),
    "sfx_portal_enter.wav": (sfx_portal_enter, (0.1, 0.5)),
    "sfx_portal_arrive.wav": (sfx_portal_arrive, (0.1, 0.5)),
    "sfx_portal_cancel.wav": (sfx_portal_cancel, (0.1, 0.5)),
    "sfx_transition.wav": (sfx_transition, (0.1, 0.5)),
    "sfx_key_pickup.wav": (sfx_key_pickup, (0.15, 0.45)),
    "sfx_door_unlock.wav": (sfx_door_unlock, (0.15, 0.45)),
    "sfx_door_bump.wav": (sfx_door_bump, (0.15, 0.45)),
    "sfx_boulder_push.wav": (sfx_boulder_push, (0.15, 0.45)),
    "sfx_boulder_break.wav": (sfx_boulder_break, (0.15, 0.45)),
    "sfx_fail_thorn.wav": (sfx_fail_thorn, (0.15, 0.9)),
    "sfx_fail_step_limit.wav": (sfx_fail_step_limit, (0.15, 0.9)),
    "sfx_clear.wav": (sfx_clear, (0.15, 0.9)),
    "sfx_restart.wav": (sfx_restart, (0.15, 0.9)),
    "sfx_error.wav": (sfx_error, (0.15, 0.9)),
}


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else OUT_ROOT
    sfx_dir = os.path.join(root, "sfx")
    bgm_dir = os.path.join(root, "bgm")
    os.makedirs(sfx_dir, exist_ok=True)
    os.makedirs(bgm_dir, exist_ok=True)

    for name, (builder, (lo, hi)) in SFX_TABLE.items():
        buf = builder()
        dur = len(buf) / SR
        peak = max(abs(x) for x in buf)
        if not (lo <= dur <= hi):
            raise SystemExit(f"{name} 时长 {dur:.3f}s 超出范围 [{lo}, {hi}]")
        if peak > 0.701:
            raise SystemExit(f"{name} 峰值 {peak:.3f} 超过 -3 dBFS")
        write_wav(os.path.join(sfx_dir, name), buf)
        print(f"sfx/{name:28s} {dur * 1000:6.1f} ms  peak={peak:.3f}")

    bgm = make_bgm_ambient()
    dur = len(bgm) / SR
    peak = max(abs(x) for x in bgm)
    if not (16.0 <= dur <= 24.0) or peak > 0.251:
        raise SystemExit("bgm_ambient 规格不符")
    if abs(bgm[0]) > 0.003 or abs(bgm[-1]) > 0.003:
        raise SystemExit("bgm_ambient 循环端点不连续")
    write_wav(os.path.join(bgm_dir, "bgm_ambient.wav"), bgm)
    print(f"bgm/bgm_ambient.wav          {dur:6.2f} s   peak={peak:.3f}")


if __name__ == "__main__":
    main()
