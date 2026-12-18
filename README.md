# Heart Monitor Simulation

A bedside patient monitor that runs live inside a 3D hospital room in Unreal Engine 5. It plays back recorded ECG, pulse and blood pressure signals from a real dataset, sent over Wi-Fi by an ESP32 (or by a Python server on your PC).

![The patient monitor showing live ECG, pulse, blood pressure, SpO2, breathing and CO2](docs/images/monitor.jpg)

**[Watch the demo video](videos/monitor_night_esp32.mp4)** (30 seconds, with the ESP32 in the corner)

## Features

- **Live waveforms:** ECG, pulse (PPG) and CO₂, sampled 125 times per second
- **Live numbers:** heart rate, blood pressure, SpO₂, breathing rate, CO₂ and temperature
- **Heartbeat beep** triggered by each beat in the ECG
- **Two servers, same data:** a Python server, or an ESP32 that works on its own
- **Hospital room** modelled in Blender, with day and night versions
- **Two cinematic camera sequences** made in Sequencer

| Day | Night |
|---|---|
| ![Hospital room by day](docs/images/room_day.jpg) | ![Hospital room at night, lit by lightning](docs/images/room_night.jpg) |

## How it works

```mermaid
flowchart LR
    A[UCI dataset] --> B[Python scripts]
    B --> C[stream_ready.json]
    C --> D[Python server]
    C --> E[ESP32 server]
    D -- WebSocket --> F[Unreal Engine monitor]
    E -- WebSocket over Wi-Fi --> F
```

The server sends one packet per second with 125 samples of each waveform and the current numbers. Unreal keeps about two seconds of data in reserve, so the lines move smoothly. When the recording ends, it starts again.

### Where the numbers come from

| Value | Source |
|---|---|
| ECG, pulse and arterial pressure waves | Recorded signals from the dataset |
| Heart rate | Calculated from the ECG |
| Blood pressure | Calculated from the arterial pressure wave |
| SpO₂ | Rough estimate from the size of the pulse wave |
| Breathing and CO₂ | Simulated |
| Temperature | Fixed at 36.8 °C |

The other labels and buttons on the screen (ALARM, FREEZE, VENTILATOR, PAIN and so on) are only visual for now.

## Getting started

You need:

- Windows with **Unreal Engine 5.8** and Visual Studio with the C++ tools
- **Python 3**
- Optional: an **ESP32** with at least 4 MB of flash, and the Arduino IDE

The processed patient data is already in the repo, so you don't need to download the dataset.

### 1. Start the Python server

```
cd data_server
pip install websockets
python server.py
```

It runs on `ws://localhost:8765`.

**Quick test without Unreal:** in `test_client/index.html`, set the `new WebSocket(...)` address to your server's address, then open the file in a browser. You should see moving waves.

### 2. Run the Unreal project

1. Open `HeartMonitorUE/HeartMonitorUE.uproject`. If Unreal asks to rebuild the modules, choose **Yes**.
2. Open `WBP_Monitor`, go to **Graph → Class Defaults**, and set **Server URL** to your server's address. For the Python server, use `ws://localhost:8765`.
3. Compile and save.
4. Open the `HospitalRoom` level and press **Play**.

## Using an ESP32 instead

![The ESP32 board running the data server](docs/images/esp32.jpg)

The ESP32 stores the whole recording (about 9.5 minutes) and sends it over Wi-Fi. The PC doesn't need to run Python.

1. In `data_server/Esp32Server`, copy `secrets.example.h` to `secrets.h` and enter your Wi-Fi name and password. Git ignores `secrets.h`.
2. In the Arduino IDE, install **esp32** by Espressif (Boards Manager) and **WebSockets** by Markus Sattler (Library Manager).
3. Open `Esp32Server.ino` and choose your board and port.
4. Set **Tools → Partition Scheme → Huge APP (3MB No OTA)**. The data doesn't fit otherwise.
5. Upload, then open the Serial Monitor at `115200`. It prints an address like `ws://192.168.1.50:8765`.
6. Put that address in **Server URL** in `WBP_Monitor`.

The PC and the ESP32 must be on the same network. Most ESP32 boards only support 2.4 GHz Wi-Fi.

## Using another patient

1. Download the [UCI Cuff-Less Blood Pressure Estimation dataset](https://archive.ics.uci.edu/dataset/340/cuff+less+blood+pressure+estimation) and put `Part_1.mat` in `data_server/data/bp_dataset/`.
2. Install the tools and list patients with a calm, regular heartbeat:

   ```
   cd data_server
   pip install h5py scipy numpy
   python find_calm.py
   ```

3. Set the record number in `extract_waveforms.py` (`records = [144]` is the current one), then run:

   ```
   python extract_waveforms.py
   python compute_vitals.py
   ```

4. For the ESP32, also run `python Esp32Server/make_esp32_data.py` and upload the sketch again.

## Project structure

| Folder | What's inside |
|---|---|
| `data_server/` | Data scripts, Python server and beep generator |
| `data_server/Esp32Server/` | ESP32 server |
| `HeartMonitorUE/` | Unreal project: monitor code, room and cinematics |
| `HeartMonitorBlender/` | Blender model of the room |
| `test_client/` | Simple browser page for testing a server |
| `docs/images/` | Pictures used in this README |

The monitor screen is drawn in C++ in [`MonitorWidget.cpp`](HeartMonitorUE/Source/HeartMonitorUE/Monitor/MonitorWidget.cpp).

## Next steps

- Alarms: flashing numbers, red lamp and alarm sound
- Working ALARM and FREEZE buttons

## Disclaimer

This is a simulation for learning and demonstration. It is not a medical device and must not be used for diagnosis or patient care.
