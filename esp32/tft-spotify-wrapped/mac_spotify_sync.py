#!/usr/bin/env python3
"""
Mac Spotify Sync for ESP32 1.8" ST7735 TFT Spotify Wrapped Display
- Reads live Now Playing from /Applications/Spotify.app via AppleScript (zero config)
- Optional Spotify Web API OAuth PKCE (--client-id) to fetch real Top Artists/Tracks/Genres
- Optional Spotify Data Export parser (--import-history <dir>) for exact minutes & stats
- Pushes Wrapped JSON + Live Now Playing over USB Serial to ESP32
"""

import argparse
import base64
import glob
import hashlib
import http.server
import json
import os
import secrets
import subprocess
import sys
import time
import urllib.parse
import urllib.request
from collections import Counter
from datetime import datetime

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DEFAULT_WRAPPED_PATH = os.path.join(SCRIPT_DIR, "wrapped_data.json")
TOKEN_CACHE_PATH = os.path.join(SCRIPT_DIR, ".spotify_token.json")
REDIRECT_URI = "http://127.0.0.1:8888/callback"


def find_esp32_port():
    patterns = [
        "/dev/cu.usbserial*",
        "/dev/cu.SLAB_USBtoUART*",
        "/dev/cu.wchusbserial*",
        "/dev/cu.usbmodem*",
    ]
    for pat in patterns:
        matches = sorted(glob.glob(pat))
        if matches:
            return matches[0]
    return None


def get_mac_spotify_now_playing():
    """Read currently playing track from macOS Spotify.app via AppleScript."""
    script = '''
    if application "Spotify" is running then
        tell application "Spotify"
            set pstate to player state as string
            if pstate is "stopped" then
                return "STOPPED"
            end if
            set tname to name of current track
            set tartist to artist of current track
            set talbum to album of current track
            set tdur to duration of current track
            set tpos to player position
            return pstate & "|||" & tname & "|||" & tartist & "|||" & talbum & "|||" & (tdur as string) & "|||" & (tpos as string)
        end tell
    else
        return "NOT_RUNNING"
    end if
    '''
    try:
        res = subprocess.run(
            ["osascript", "-e", script],
            capture_output=True,
            text=True,
            timeout=2,
        )
        out = res.stdout.strip()
        if not out or out in ("NOT_RUNNING", "STOPPED"):
            return None
        parts = out.split("|||")
        if len(parts) < 6:
            return None
        pstate, track, artist, album, dur_ms, pos_sec = parts[:6]
        dur_s = max(1, int(float(dur_ms) / 1000.0))
        pos_s = max(0, int(float(pos_sec)))
        return {
            "type": "now_playing",
            "playing": pstate == "playing",
            "track": track,
            "artist": artist,
            "album": album,
            "pos": pos_s,
            "dur": dur_s,
        }
    except Exception:
        return None


def spotify_oauth_pkce(client_id):
    """Run zero-dependency OAuth 2.0 PKCE flow in default browser."""
    verifier = secrets.token_urlsafe(64)
    challenge = (
        base64.urlsafe_b64encode(hashlib.sha256(verifier.encode()).digest())
        .decode()
        .rstrip("=")
    )
    scopes = "user-top-read user-read-private"
    auth_url = "https://accounts.spotify.com/authorize?" + urllib.parse.urlencode(
        {
            "client_id": client_id,
            "response_type": "code",
            "redirect_uri": REDIRECT_URI,
            "code_challenge_method": "S256",
            "code_challenge": challenge,
            "scope": scopes,
        }
    )

    auth_code = {"code": None}

    class CallbackHandler(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            qs = urllib.parse.parse_qs(urllib.parse.urlparse(self.path).query)
            auth_code["code"] = qs.get("code", [None])[0]
            self.send_response(200)
            self.send_header("Content-Type", "text/html")
            self.end_headers()
            self.wfile.write(b"<h2>Spotify Connected! You can close this tab.</h2>")

        def log_message(self, format, *args):
            pass

    server = http.server.HTTPServer(("127.0.0.1", 8888), CallbackHandler)
    print(f"Opening browser for Spotify login...\n{auth_url}")
    subprocess.run(["open", auth_url], check=False)
    server.handle_request()
    server.server_close()

    if not auth_code["code"]:
        raise RuntimeError("Spotify OAuth failed: no authorization code received.")

    data = urllib.parse.urlencode(
        {
            "client_id": client_id,
            "grant_type": "authorization_code",
            "code": auth_code["code"],
            "redirect_uri": REDIRECT_URI,
            "code_verifier": verifier,
        }
    ).encode()
    req = urllib.request.Request("https://accounts.spotify.com/api/token", data=data)
    with urllib.request.urlopen(req, timeout=10) as resp:
        token_data = json.loads(resp.read().decode())
    with open(TOKEN_CACHE_PATH, "w") as f:
        json.dump(token_data, f)
    return token_data["access_token"]


def spotify_api_get(endpoint, token):
    req = urllib.request.Request(
        f"https://api.spotify.com/v1/{endpoint}",
        headers={"Authorization": f"Bearer {token}"},
    )
    with urllib.request.urlopen(req, timeout=10) as resp:
        return json.loads(resp.read().decode())


def fetch_wrapped_from_api(client_id, base_data):
    token = None
    if os.path.exists(TOKEN_CACHE_PATH):
        try:
            with open(TOKEN_CACHE_PATH) as f:
                token = json.load(f).get("access_token")
            spotify_api_get("me", token)
        except Exception:
            token = None

    if not token:
        token = spotify_oauth_pkce(client_id)

    me = spotify_api_get("me", token)
    top_artists = spotify_api_get("me/top/artists?time_range=long_term&limit=5", token)
    top_tracks = spotify_api_get("me/top/tracks?time_range=long_term&limit=5", token)

    wrapped = dict(base_data)
    wrapped["type"] = "wrapped"
    wrapped["user"] = (me.get("display_name") or wrapped.get("user", "SPOTIFY")).upper()[:14]

    artists_out = []
    genre_counter = Counter()
    for idx, a in enumerate(top_artists.get("items", [])[:5]):
        artists_out.append({"name": a["name"], "plays": max(100, 900 - idx * 140)})
        for g in a.get("genres", []):
            genre_counter[g.title()] += 1
    if artists_out:
        wrapped["artists"] = artists_out

    tracks_out = []
    for t in top_tracks.get("items", [])[:5]:
        artist_name = t["artists"][0]["name"] if t.get("artists") else "Unknown"
        tracks_out.append({"title": t["name"], "artist": artist_name})
    if tracks_out:
        wrapped["tracks"] = tracks_out

    if genre_counter:
        top_g = genre_counter.most_common(5)
        total_g = sum(c for _, c in top_g)
        wrapped["genres"] = [
            {"name": g[:14], "pct": max(5, round(c * 100 / total_g))}
            for g, c in top_g
        ]

    return wrapped


def import_spotify_history(history_dir, base_data):
    """Parse Spotify Streaming_History_Audio_*.json / StreamingHistory*.json export."""
    files = sorted(glob.glob(os.path.join(history_dir, "*Streaming*History*.json")))
    if not files:
        raise FileNotFoundError(f"No Spotify Streaming History JSON files found in {history_dir}")

    total_ms = 0
    artist_ms = Counter()
    artist_plays = Counter()
    track_plays = Counter()
    hour_counts = Counter()

    for fp in files:
        with open(fp, encoding="utf-8") as f:
            entries = json.load(f)
        for e in entries:
            ms = e.get("ms_played") or e.get("msPlayed") or 0
            if ms < 15000:
                continue
            total_ms += ms
            artist = e.get("master_metadata_album_artist_name") or e.get("artistName")
            track = e.get("master_metadata_track_name") or e.get("trackName")
            ts = e.get("ts") or e.get("endTime")
            if artist:
                artist_ms[artist] += ms
                artist_plays[artist] += 1
            if track and artist:
                track_plays[(track, artist)] += 1
            if ts:
                try:
                    dt = datetime.fromisoformat(ts.replace("Z", "+00:00"))
                    hour_counts[dt.hour] += 1
                except Exception:
                    pass

    wrapped = dict(base_data)
    wrapped["type"] = "wrapped"
    wrapped["minutes"] = max(1, total_ms // 60000)
    wrapped["songs"] = sum(track_plays.values())
    wrapped["artists"] = [
        {"name": a, "plays": artist_plays[a]} for a, _ in artist_ms.most_common(5)
    ]
    wrapped["tracks"] = [
        {"title": t, "artist": a} for (t, a), _ in track_plays.most_common(5)
    ]
    if hour_counts:
        peak_h = hour_counts.most_common(1)[0][0]
        suffix = "AM" if peak_h < 12 else "PM"
        h12 = peak_h % 12 or 12
        wrapped["peak"] = f"{h12} {suffix}"
    return wrapped


def main():
    parser = argparse.ArgumentParser(description="Sync Mac Spotify & Wrapped data to ESP32 TFT")
    parser.add_argument("--port", help="Serial port (auto-detected if omitted)")
    parser.add_argument("--baud", type=int, default=115200, help="Baud rate (default 115200)")
    parser.add_argument("--wrapped", default=DEFAULT_WRAPPED_PATH, help="Path to wrapped_data.json")
    parser.add_argument("--client-id", help="Optional Spotify Developer Client ID for OAuth API sync")
    parser.add_argument("--import-history", help="Optional path to Spotify data export folder")
    parser.add_argument("--dry-run", action="store_true", help="Print payloads without opening serial")
    args = parser.parse_args()

    with open(args.wrapped, encoding="utf-8") as f:
        wrapped_data = json.load(f)

    if args.import_history:
        print(f"Importing Spotify history from {args.import_history}...")
        wrapped_data = import_spotify_history(args.import_history, wrapped_data)
        with open(args.wrapped, "w", encoding="utf-8") as f:
            json.dump(wrapped_data, f, indent=2)
        print(f"Updated {args.wrapped} with {wrapped_data['minutes']} minutes.")

    if args.client_id:
        print("Fetching real Top Artists/Tracks/Genres from Spotify Web API...")
        wrapped_data = fetch_wrapped_from_api(args.client_id, wrapped_data)
        with open(args.wrapped, "w", encoding="utf-8") as f:
            json.dump(wrapped_data, f, indent=2)
        print(f"Updated {args.wrapped} for user {wrapped_data['user']}.")

    if args.dry_run:
        print("WRAPPED PAYLOAD:")
        print(json.dumps(wrapped_data))
        np = get_mac_spotify_now_playing()
        print("MAC SPOTIFY NOW PLAYING:")
        print(json.dumps(np))
        return

    try:
        import serial
    except ImportError:
        print("pyserial not installed. Run: pip install pyserial", file=sys.stderr)
        sys.exit(1)

    port = args.port or find_esp32_port()
    if not port:
        print("Could not find ESP32 serial port. Pass --port /dev/cu.usbserial-XXXX", file=sys.stderr)
        sys.exit(1)

    print(f"Connecting to ESP32 on {port} @ {args.baud}...")
    ser = serial.Serial(port, args.baud, timeout=0.5)
    time.sleep(2.0)  # Wait for ESP32 boot

    # Push full Wrapped data
    ser.write((json.dumps(wrapped_data) + "\n").encode("utf-8"))
    print("Sent Wrapped data to ESP32 (saved to flash).")

    last_payload = None
    print("Streaming live Mac Spotify playback... Press Ctrl+C to stop.")
    try:
        while True:
            np = get_mac_spotify_now_playing()
            if np and np != last_payload:
                ser.write((json.dumps(np) + "\n").encode("utf-8"))
                state = "PLAYING" if np["playing"] else "PAUSED"
                print(f"[{state}] {np['track']} — {np['artist']}")
                last_payload = np
            time.sleep(1.0)
    except KeyboardInterrupt:
        print("\nStopped.")
    finally:
        ser.close()


if __name__ == "__main__":
    main()
