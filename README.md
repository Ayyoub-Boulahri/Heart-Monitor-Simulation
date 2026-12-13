# Data Server

## Dataset
UCI Cuff-Less Blood Pressure Estimation
- Download: https://archive.ics.uci.edu/dataset/340/cuff+less+blood+pressure+estimation
- Place `Part_1.mat` in `./data/bp_dataset/`

## Run
```
pip install h5py scipy numpy
python extract_waveforms.py
python compute_vitals.py
python server.py
```