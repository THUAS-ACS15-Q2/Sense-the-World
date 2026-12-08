from datetime import datetime, timedelta, timezone
import os

from dotenv import load_dotenv
import pandas as panda
import streamlit as st
import requests

load_dotenv()
API_URL = os.environ.get("API_URL")
API_PASSWORD = os.environ.get("API_PASSWORD")

COLORS = ["red", "orange", "yellow", "green", "purple"]
# HEX colors for default pack skittles
HEX = {"red": "#d62728", "orange": "#ff7f0e", "yellow": "#e6c200", "green": "#2ca02c", "purple": "#7b2cbf"}

st.set_page_config(page_title = "Skittle sorter stats", layout = "centered")
st.title("Skittle sorter stats")

# refresh every 10s
@st.fragment(run_every = 10)
def show_stats():
    try:
        # request data
        response = requests.get(f"{API_URL}/sortsessions", timeout = 5, headers = {"X-API-Password": API_PASSWORD})
    except requests.RequestException as error:
        st.error(f"Can't reach the API at {API_URL}: {error}")
        return

    if response.status_code == 404:
        st.info("No sorting session recorded yet.")
        return
    if not response.ok:
        st.error(f"API returned {response.status_code}")
        return

    s = response.json()
    started = datetime.fromisoformat(s["started"])

    if s["ended"] is None:
        # max() so a board clock slightly ahead doesn't show negative time
        elapsed = max(datetime.now(timezone.utc) - started, timedelta(0))
        status = "running"
    else:
        elapsed = datetime.fromisoformat(s["ended"]) - started
        status = "finished"

    sorted_total = sum(s[c] for c in COLORS)

    # table columns
    status_col, started_col, ended_col = st.columns(3)
    status_col.metric("Status", status)
    # show local time, time only so it fits the column
    started_col.metric("Started", started.astimezone().strftime("%H:%M:%S"))
    ended_col.metric("Ended", "-" if s["ended"] is None else datetime.fromisoformat(s["ended"]).astimezone().strftime("%H:%M:%S"))

    duration, sorts, rejected = st.columns(3)
    duration.metric("Duration", str(elapsed).split(".")[0])
    sorts.metric("Sorted", sorted_total)
    rejected.metric("Rejects", s["rejects"])

    # one column per color so each bar gets its own skittle color
    # map values and color hexes
    colorbars = [{color: s[color] for color in COLORS}]
    hexes = [HEX[color] for color in COLORS]

    counts = panda.DataFrame(colorbars)
    st.bar_chart(counts, color = hexes, stack = False)
    st.dataframe(counts, hide_index = True)

show_stats()

st.divider()
st.caption("THUAS Q2 ACS - Group 15")