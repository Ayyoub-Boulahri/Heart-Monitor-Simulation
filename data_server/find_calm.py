"""Lists dataset records with a calm, regular heartbeat (useful for extract_waveforms.py)."""
import h5py
import numpy as np
from scipy.signal import find_peaks

fs = 125
f = h5py.File('./data/bp_dataset/Part_1.mat', 'r')
refs = f['Part_1']

for i in range(300):
    record = np.array(f[refs[i, 0]])
    ppg, abp, ecg = record[:, 0], record[:, 1], record[:, 2]

    peaks, _ = find_peaks(ecg, height=0.6, distance=int(0.2 * fs))
    if len(peaks) < 100:
        continue
    gaps = np.diff(peaks)
    hr = 60 * fs / np.median(gaps)
    irregular = gaps.std() / gaps.mean()
    if not (65 <= hr <= 85 and irregular < 0.1):
        continue

    # The monitor beeps when the ECG rises through 0.6, so count those too
    rises = np.sum((ecg[:-1] < 0.6) & (ecg[1:] >= 0.6))
    sys_bp = np.median(abp[find_peaks(abp, distance=int(0.6 * fs))[0]])
    dia_bp = np.median(abp[find_peaks(-abp, distance=int(0.6 * fs))[0]])
    print(f"Record {i}: {len(ecg) / fs:.0f}s HR {hr:.0f} irregular {irregular:.3f} "
          f"beats {len(peaks)} rises {rises} BP {sys_bp:.0f}/{dia_bp:.0f} "
          f"PPG {ppg.min():.2f}-{ppg.max():.2f}")
