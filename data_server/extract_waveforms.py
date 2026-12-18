import h5py
import numpy as np
import json
import os

f = h5py.File('./data/bp_dataset/Part_1.mat', 'r')
refs = f['Part_1']

fs = 125
# Which records to use. Run find_calm.py to list calm patients.
# 144 = calm (HR about 79). range(5) = fast heartbeat (HR about 123).
records = [144]

ecg_all = []
ppg_all = []
abp_all = []

for i in records:
    record = np.array(f[refs[i, 0]])
    ppg_all.append(record[:, 0])
    abp_all.append(record[:, 1])
    ecg_all.append(record[:, 2])
    print(f"Record {i}: {record.shape}")

ecg = np.concatenate(ecg_all)
ppg = np.concatenate(ppg_all)
abp = np.concatenate(abp_all)

print(f"Total: {len(ecg)} samples ({len(ecg)/fs:.0f} sec)")

os.makedirs('./processed', exist_ok=True)

output = {
    "fs": fs,
    "duration_sec": len(ecg) / fs,
    "channels": {
        "ecg": ecg.tolist(),
        "ppg": ppg.tolist(),
        "abp": abp.tolist()
    }
}

with open('./processed/waveforms.json', 'w') as f2:
    json.dump(output, f2)

print("Saved to ./processed/waveforms.json")