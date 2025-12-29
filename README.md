# Spotify Arduino LCD Display

A hardware–software project that displays the currently playing Spotify track
(title and artist) on a 16x2 LCD and allows basic playback control using an IR
remote.

The system uses an Arduino for hardware I/O and a Python bridge to communicate
with the Spotify Web API.

---

## Features
- Displays track title and artist on a 16x2 LCD
- Smooth scrolling for long text
- IR remote control:
  - Play / Pause
  - Next / Previous track
  - Volume up / down
- Serial communication between Arduino and Python

---

## Hardware Used
- Arduino (Uno or compatible)
- 16x2 LCD (HD44780 compatible)
- IR receiver + remote
- Potentiometer (LCD contrast)
- Jumper wires

---

## Software
- Arduino C++
- Python 3
- Spotify Web API (Spotipy)

---

## Setup

### 1. Install Python dependencies
```bash
pip install -r requirements.txt