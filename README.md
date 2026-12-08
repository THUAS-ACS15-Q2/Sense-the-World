# Skittle Sorter

Code for a Skittle Sorter and stats dashboard, made as Group 15's
Q2 project for the ACS course at The Hague University of Applied Sciences.

The project uses C++ for the ESP32's code and Python for the dashboard,
which the board can send stats to.

## Requirements

### For dashboard:
- Python & pip
- Install requirements with `pip install -r requirements.txt`

### For ESP32:
- **TBD**

## How to run

### For dashboard:

1. Copy `.env.example` to `stats_dash`, rename it to `.env`.
2. Set a good password in `.env` and pass it on to your ESP32, so that it knows to send it with the header.
3. Run (or set up a service to do it) `py`/`python`/`python3` `server.py` to set up the stat REST API.
4. Load the dashboard with `streamlit run dashboard.py`.

**Ports**: 8000 for POSTing stats, 8501 for dashboard.