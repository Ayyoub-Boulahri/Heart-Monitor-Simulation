import json
import numpy as np
from scipy.signal import find_peaks

data = json.load(open('./processed/waveforms.json'))
ecg = np.array(data['channels']['ecg'])
ppg = np.array(data['channels']['ppg'])
abp = np.array(data['channels']['abp'])
fs = data['fs']
t_full = np.arange(len(ecg)) / fs

peaks, _ = find_peaks(ecg, height=0.6, distance=int(0.2 * fs))
print(f"R-peaks found: {len(peaks)}")

# ABP: systolic (peaks) and diastolic (troughs) ---
abp_peaks, _ = find_peaks(abp, distance=int(0.6 * fs))
abp_troughs, _ = find_peaks(-abp, distance=int(0.6 * fs))

# --- Respiration (synthetic) ---
rr = 16 + np.random.uniform(-2, 2)
resp = np.sin(2 * np.pi * (rr / 60) * t_full)
resp += np.random.normal(0, 0.02, len(t_full))

# --- ETCO2 (synthetic) ---
breath_period = int(fs * 60 / rr)
etco2 = np.zeros(len(ecg))
for i in range(0, len(ecg) - breath_period, breath_period):
    rise_end = i + int(breath_period * 0.10)
    plateau_end = i + int(breath_period * 0.50)
    fall_end = i + int(breath_period * 0.60)
    etco2[i:rise_end] = np.linspace(0, 40, rise_end - i)
    etco2[rise_end:plateau_end] = 40
    etco2[plateau_end:fall_end] = np.linspace(40, 0, fall_end - plateau_end)
etco2 += np.random.normal(0, 0.3, len(etco2))
etco2 = np.clip(etco2, 0, 50)

# --- Per-second vitals ---
vitals = []
for sec in range(int(len(ecg) / fs)):
    ws = sec * fs
    we = (sec + 1) * fs

    # HR from R-peaks in the last 5 seconds
    p_in = peaks[(peaks >= we - 5 * fs) & (peaks < we)]
    if len(p_in) >= 2:
        hr = 60 / (np.diff(p_in).mean() / fs)
    else:
        hr = vitals[-1]['hr'] if vitals else 72

    # BP from ABP peaks/troughs near this second
    abp_p = abp_peaks[(abp_peaks >= ws) & (abp_peaks < we)]
    abp_t = abp_troughs[(abp_troughs >= ws) & (abp_troughs < we)]
    sys_bp = float(abp[abp_p].mean()) if len(abp_p) > 0 else (vitals[-1]['bp_sys'] if vitals else 120)
    dia_bp = float(abp[abp_t].mean()) if len(abp_t) > 0 else (vitals[-1]['bp_dia'] if vitals else 70)
    mean_bp = dia_bp + (sys_bp - dia_bp) / 3

    # SpO2 from PPG amplitude (estimate)
    ppg_window = ppg[ws:we]
    spo2 = int(np.clip(96 + (ppg_window.max() - ppg_window.min()) * 2, 94, 100))

    vitals.append({
        "t": sec,
        "hr": round(float(hr)),
        "spo2": spo2,
        "bp_sys": round(float(sys_bp)),
        "bp_dia": round(float(dia_bp)),
        "bp_mean": round(float(mean_bp)),
        "rr": int(rr + np.random.randint(-1, 2)),
        "temp": 36.8
    })

# save into json file
output = {
    "fs": fs,
    "duration_sec": data['duration_sec'],
    "waveforms": {
        "ecg": ecg.tolist(),
        "ppg": ppg.tolist(),
        "abp": abp.tolist(),
        "resp": resp.tolist(),
        "etco2": etco2.tolist()
    },
    "vitals": vitals
}

with open('./processed/stream_ready.json', 'w') as f:
    json.dump(output, f)

print(f"Done - {len(vitals)} seconds of data -> ./processed/stream_ready.json")