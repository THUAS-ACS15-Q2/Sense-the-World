from datetime import datetime, timedelta, timezone
import hmac
import os

from dotenv import load_dotenv
from flask import Flask, jsonify, request

load_dotenv()
app = Flask(__name__)

# Usage guide for ESP32
# POST JSON to <server IP>:8000 and also add "X-API-Password" to ur header
#
# ```json
# {
#     "started": "2026-12-08T10:00:00Z", // use Z for UTC or +xx:xx for offset based on TZ!
#     "ended": null, // or a datetime if done!
#     "red": 0,
#     "orange": 0,
#     "yellow": 0,
#     "green": 0,
#     "purple": 0,
#     "rejects": 0
# }
# ```

COLORS = ("red", "orange", "yellow", "green", "purple")
COUNT_FIELDS = COLORS + ("rejects",)

# stop huge numbers from crashing server
MAX_COUNT = 1000

# shared secret env password for API
API_PASSWORD = os.environ.get("API_PASSWORD", "")
if not API_PASSWORD:
    raise RuntimeError("API_PASSWORD is not set, add to .env pleae")

# hold last sort session in mem
# TODO: store in db so they persist between memory
# and can have multiple sessions
session = None


def parse_time(value):
    # converts from ISO format to datetime object,
    # so needs ISO time with Z or an offset, else we'd have to guess the timezone
    if not isinstance(value, str):
        return None
    try:
        parsed = datetime.fromisoformat(value.strip())
    except ValueError:
        return None
    # return 400 for no TZ
    if parsed.tzinfo is None:
        return None
    return parsed.isoformat()

@app.route("/sortsessions", methods=["GET", "POST"])
def get_sorting_sessions():
    global session

    if request.method == "GET":
        if session is None:
            return jsonify({"error": "no session recorded yet"}), 404
        return jsonify(session)

    # compare API password with HMAC
    token = request.headers.get("X-API-Password", "")
    if not hmac.compare_digest(token.encode(), API_PASSWORD.encode()):
        return jsonify({"error": "missing/wrong X-API-Password"}), 401

    # replace data so the ESP32 can post with date: null even if it's not done
    data = request.get_json(silent = True)

    if not isinstance(data, dict):
        return jsonify({"error": "request must be a JSON object"}), 400

    started = parse_time(data.get("started"))
    if started is None:
        return jsonify({"error": "started must be a current ISO timestamp with Z or an offset"}), 400

    # ended is null while the session is still running
    ended = None
    if data.get("ended") is not None:
        ended = parse_time(data["ended"])
        if ended is None:
            return jsonify({"error": "ended must be a current ISO timestamp with Z or an offset, or null"}), 400
        # compare datetimes
        if datetime.fromisoformat(ended) < datetime.fromisoformat(started):
            return jsonify({"error": "ended is before started"}), 400

    counts = {}
    for field in COUNT_FIELDS:
        value = data.get(field)
        # reject bools so they don't turn into 1 on convert
        if not isinstance(value, int) or isinstance(value, bool) or not 0 <= value <= MAX_COUNT:
            return jsonify({"error": f"{field} must be an integer from 0 to {MAX_COUNT}"}), 400
        counts[field] = value

    # store last session
    session = {"started": started, "ended": ended, **counts}
    return jsonify(session), 201


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=8000)
