import os
import time
import threading
import serial
import serial.tools.list_ports
from spotipy import Spotify
from spotipy.oauth2 import SpotifyOAuth

SCOPE = "user-read-playback-state user-modify-playback-state user-read-currently-playing user-modify-playback-state"
BAUD = 115200
POLL_SEC = 0.5

CLIENT_ID = os.getenv("SPOTIPY_CLIENT_ID")
CLIENT_SECRET = os.getenv("SPOTIPY_CLIENT_SECRET")
REDIRECT_URI = os.getenv("SPOTIPY_REDIRECT_URI", "http://127.0.0.1:8888/callback")
CACHE = os.path.expanduser("~/.cache/spotipy/arduino-bridge-token.json")
ARDUINO_PORT = os.getenv("ARDUINO_PORT")

if not CLIENT_ID or not CLIENT_SECRET:
    raise SystemExit("Set SPOTIPY_CLIENT_ID and SPOTIPY_CLIENT_SECRET.")

def make_spotify():
    return Spotify(auth_manager=SpotifyOAuth(
        client_id=CLIENT_ID,
        client_secret=CLIENT_SECRET,
        redirect_uri=REDIRECT_URI,
        scope=SCOPE,
        cache_path=CACHE,
    ))

def find_port():
    if ARDUINO_PORT:
        return ARDUINO_PORT
    ports = list(serial.tools.list_ports.comports())
    for p in ports:
        dev = (p.device or "").lower()
        if "bluetooth" not in dev and "debug" not in dev:
            return p.device
    return None

def open_serial():
    port = find_port()
    if not port:
        raise SystemExit("No serial port found. Set ARDUINO_PORT.")
    ser = serial.Serial(port, BAUD, timeout=1)
    time.sleep(2)  # let Arduino reboot
    return ser

def clean(s: str, n=32) -> str:
    return (s or "-").replace("|", "/").replace("\n", " ").replace("\r", " ")[:n]

def now_playing(sp):
    cur = sp.current_user_playing_track() or {}
    item = cur.get("item") or {}
    if not item:
        return "NP|--|--|0|1|0|0"

    title = clean(item.get("name"))
    artists = item.get("artists") or []
    artist = clean((artists[0] or {}).get("name") if artists else "-")

    progress = int(cur.get("progress_ms") or 0)
    duration = int(item.get("duration_ms") or 1)
    playing = 1 if cur.get("is_playing") else 0
    return f"NP|{title}|{artist}|{progress}|{duration}|0|{playing}"

def handle_commands(sp, ser):
    last_pb_check = 0
    last_volume = 0

    while True:
        line = ser.readline().decode(errors="ignore").strip()
        if not line.startswith("CMD:"):
            continue

        cmd = line[4:]

        try:
            if cmd in ("TOGGLE", "VOLUP", "VOLDOWN"):
                pb = sp.current_playback() or {}
                is_playing = bool(pb.get("is_playing"))
                dev = pb.get("device") or {}
                last_volume = int(dev.get("volume_percent") or 0)

            if cmd == "NEXT":
                sp.next_track()
            elif cmd == "PREV":
                sp.previous_track()
            elif cmd == "TOGGLE":
                sp.pause_playback() if is_playing else sp.start_playback()
            elif cmd == "VOLUP":
                sp.volume(min(100, last_volume + 5))
            elif cmd == "VOLDOWN":
                sp.volume(max(0, last_volume - 5))

        except Exception as e:
            print("Command error:", e)
            time.sleep(0.2)

def main():
    os.makedirs(os.path.dirname(CACHE), exist_ok=True)

    sp = make_spotify()
    ser = open_serial()

    threading.Thread(target=handle_commands, args=(sp, ser), daemon=True).start()

    while True:
        try:
            ser.write((now_playing(sp) + "\n").encode())
        except Exception:
            pass
        time.sleep(POLL_SEC)

if __name__ == "__main__":
    main()