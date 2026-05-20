"""
ESP32-S3 Smart Camera - Local Test Server

Provides:
  - HTTP POST /upload   : Receive JPEG photos from ESP32
  - HTTP GET  /led      : Simple web UI to control ESP32 LEDs
  - MQTT bridge         : Publish LED commands to ESP32

Usage:
  1. Install: pip install flask paho-mqtt
  2. Run:     python server.py
  3. Web UI:  http://<your-ip>:8080/
"""

import os
import json
import datetime
from flask import Flask, request, render_template_string

app = Flask(__name__)

UPLOAD_DIR = "photos"
os.makedirs(UPLOAD_DIR, exist_ok=True)

# --- Configuration ---
MQTT_BROKER_HOST = "localhost"
MQTT_BROKER_PORT = 1883
DEVICE_ID = "esp32-cam-001"

# Try to import paho-mqtt for MQTT LED control
mqtt_client = None
try:
    import paho.mqtt.client as mqtt
    mqtt_client = mqtt.Client()
    mqtt_client.connect(MQTT_BROKER_HOST, MQTT_BROKER_PORT, 60)
    mqtt_client.loop_start()
    print(f"MQTT connected to {MQTT_BROKER_HOST}:{MQTT_BROKER_PORT}")
except Exception as e:
    print(f"MQTT not available ({e}) - LED control will be unavailable")

HTML_TEMPLATE = """
<!DOCTYPE html>
<html lang="zh">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1.0">
<title>ESP32 Camera Control</title>
<style>
  body { font-family: Arial, sans-serif; max-width: 800px; margin: 0 auto; padding: 20px; }
  .section { border: 1px solid #ddd; border-radius: 8px; padding: 16px; margin: 12px 0; }
  h2 { margin-top: 0; }
  .led-grid { display: flex; gap: 12px; }
  .led-card { flex: 1; text-align: center; padding: 12px; border-radius: 8px; background: #f5f5f5; }
  .led-card.on { background: #ffd700; }
  button { padding: 10px 20px; font-size: 16px; border: none; border-radius: 6px; cursor: pointer; }
  .btn-on { background: #4CAF50; color: white; }
  .btn-off { background: #f44336; color: white; }
  .photos { display: grid; grid-template-columns: repeat(auto-fill, minmax(200px, 1fr)); gap: 10px; }
  .photos img { width: 100%; border-radius: 4px; }
  .status { color: #666; font-size: 12px; }
</style>
</head>
<body>
<h1>ESP32 Smart Camera Control</h1>

<div class="section">
  <h2>LED Control</h2>
  <div class="led-grid">
    {% for i in range(3) %}
    <div class="led-card" id="led{{i}}">
      <h3>LED {{i+1}}</h3>
      <p>GPIO {{18+i}}</p>
      <button class="btn-on" onclick="led_cmd({{i}},1)">ON</button>
      <button class="btn-off" onclick="led_cmd({{i}},0)">OFF</button>
    </div>
    {% endfor %}
  </div>
</div>

<div class="section">
  <h2>Photos ({{photos|length}})</h2>
  <div class="photos">
    {% for p in photos %}
    <div>
      <a href="/photos/{{p}}"><img src="/photos/{{p}}" alt="{{p}}"></a>
      <p class="status">{{p}}</p>
    </div>
    {% endfor %}
  </div>
</div>

<script>
function led_cmd(led, state) {
  fetch('/api/led', {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify({led: led, state: state})
  })
  .then(r => r.json())
  .then(data => {
    const card = document.getElementById('led'+led);
    card.className = 'led-card' + (state ? ' on' : '');
  });
}
</script>
</body>
</html>
"""

@app.route("/")
def index():
    photos = sorted(os.listdir(UPLOAD_DIR), reverse=True)[:20]
    return render_template_string(HTML_TEMPLATE, photos=photos)

@app.route("/upload", methods=["POST"])
def upload():
    """Receive photo upload from ESP32"""
    data = request.get_data()
    filename = request.headers.get("X-Filename", "unknown.jpg")
    filepath = os.path.join(UPLOAD_DIR, filename)

    with open(filepath, "wb") as f:
        f.write(data)

    size_kb = len(data) / 1024.0
    print(f"[{datetime.datetime.now()}] Photo received: {filename} ({size_kb:.1f} KB)")
    return {"status": "ok", "filename": filename, "size": len(data)}

@app.route("/api/led", methods=["POST"])
def api_led():
    """Send LED command via MQTT to ESP32"""
    body = request.get_json()
    led = body.get("led", 0)
    state = body.get("state", 0)

    if mqtt_client:
        topic = f"device/{DEVICE_ID}/led/control"
        payload = json.dumps({"led": led, "state": state})
        mqtt_client.publish(topic, payload, qos=1)
        print(f"MQTT -> {topic}: {payload}")

    return {"status": "ok", "led": led, "state": state}

# Serve uploaded photos
@app.route("/photos/<filename>")
def serve_photo(filename):
    from flask import send_from_directory
    return send_from_directory(UPLOAD_DIR, filename)

if __name__ == "__main__":
    print("=" * 50)
    print("  ESP32 Smart Camera - Test Server")
    print(f"  Upload endpoint:  http://0.0.0.0:8080/upload")
    print(f"  Web control UI:   http://0.0.0.0:8080/")
    print(f"  Photos directory: {os.path.abspath(UPLOAD_DIR)}/")
    print("=" * 50)
    app.run(host="0.0.0.0", port=8080, debug=False)
