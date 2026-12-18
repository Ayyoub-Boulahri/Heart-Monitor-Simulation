import asyncio
import json
import sys
import websockets

# Optional: python server.py ./processed/stream_fast_hr.json
path = sys.argv[1] if len(sys.argv) > 1 else './processed/stream_ready.json'
data = json.load(open(path))
fs = data['fs']
waveforms = data['waveforms']
vitals = data['vitals']
total_samples = len(waveforms['ecg'])

print(f"Loaded {total_samples} samples, {len(vitals)} sec of vitals")

async def stream(websocket):
    print("Client connected")
    sample_i = 0
    sec_i = 0

    while True:
        if sample_i >= total_samples:
            sample_i = 0  # loop back
            sec_i = 0

        batch_end = min(sample_i + fs, total_samples)
        
        packet = {
            "type": "waveforms",
            "fs": fs,
            "ecg": waveforms['ecg'][sample_i:batch_end],
            "ppg": waveforms['ppg'][sample_i:batch_end],
            "abp": waveforms['abp'][sample_i:batch_end],
            "resp": waveforms['resp'][sample_i:batch_end],
            "etco2": waveforms['etco2'][sample_i:batch_end],
        }

        if sec_i < len(vitals):
            packet["vitals"] = vitals[sec_i]

        await websocket.send(json.dumps(packet))
        sample_i = batch_end
        sec_i += 1

        await asyncio.sleep(1.0)  

async def main():
    async with websockets.serve(stream, "localhost", 8765):
        print("WebSocket server running on ws://localhost:8765")
        await asyncio.Future()  # run forever

asyncio.run(main())