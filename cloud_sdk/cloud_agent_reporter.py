#!/usr/bin/env python3
"""
Zero-dependency Cloud Agent Telemetry Reporter for AgentMonitorQt v1.0.0
Works out-of-the-box on Google Colab, Kaggle, RunPod, Vast.ai, or any Linux VPS.

© 2027 The Hackers | Ali Al-Kazaly (علي عاصف) – aLi GeNiUs
https://www.youtube.com/@aLiGeNiUs.TheHackers
"""

import json
import os
import socket
import subprocess
import threading
import time
import urllib.request


def detect_platform() -> str:
    if "COLAB_GPU" in os.environ or "COLAB_RELEASE_TAG" in os.environ:
        return "Colab"
    if "KAGGLE_KERNEL_RUN_TYPE" in os.environ:
        return "Kaggle"
    if "RUNPOD_POD_ID" in os.environ:
        return "RunPod"
    if "VAST_CONTAINERLABEL" in os.environ:
        return "VastAI"
    return "Cloud"


def read_gpu_vram_mb() -> float:
    try:
        out = subprocess.check_output(
            ["nvidia-smi", "--query-gpu=memory.used", "--format=csv,noheader,nounits"],
            stderr=subprocess.DEVNULL,
            text=True,
            timeout=2,
        )
        return float(out.strip().splitlines()[0])
    except Exception:
        return 0.0


def read_ram_mb() -> float:
    try:
        with open("/proc/self/status", "r", encoding="utf-8") as f:
            for line in f:
                if line.startswith("VmRSS:"):
                    return round(int(line.split()[1]) / 1024.0, 1)
    except Exception:
        pass
    return 0.0


def read_cpu_percent() -> float:
    try:
        cores = os.cpu_count() or 1
        load1 = os.getloadavg()[0]
        return round(min(100.0, (load1 / cores) * 100.0), 1)
    except Exception:
        return 0.0


class CloudAgentReporter:
    def __init__(self, monitor_url: str, agent_id: str, token: str = "", platform: str = ""):
        self.monitor_url = monitor_url.rstrip("/")
        self.agent_id = agent_id
        self.token = token
        self.platform = platform or detect_platform()
        self.task = "idle"
        self._stop = threading.Event()
        self._thread = None

    def _post(self, endpoint: str, payload: dict) -> bool:
        headers = {"Content-Type": "application/json"}
        if self.token:
            headers["X-Monitor-Token"] = self.token
        data = json.dumps(payload).encode("utf-8")
        req = urllib.request.Request(self.monitor_url + endpoint, data=data, headers=headers)
        try:
            with urllib.request.urlopen(req, timeout=5) as resp:
                return resp.status == 200
        except Exception:
            return False

    def set_task(self, task: str) -> None:
        self.task = task

    def report_event(self, event_type: str, content: str) -> bool:
        return self._post("/event", {
            "agent_id": self.agent_id,
            "type": event_type,
            "content": str(content),
        })

    def send_heartbeat(self) -> bool:
        return self._post("/heartbeat", {
            "agent_id": self.agent_id,
            "platform": self.platform,
            "host": socket.gethostname(),
            "cpu_percent": read_cpu_percent(),
            "ram_mb": read_ram_mb(),
            "gpu_vram_mb": read_gpu_vram_mb(),
            "status": "running",
            "task": self.task,
        })

    def start(self, interval_sec: float = 5.0) -> "CloudAgentReporter":
        if self._thread and self._thread.is_alive():
            return self
        self._stop.clear()

        def _loop():
            while not self._stop.is_set():
                self.send_heartbeat()
                self._stop.wait(interval_sec)

        self._thread = threading.Thread(target=_loop, daemon=True)
        self._thread.start()
        self.report_event("cloud", f"Connected from {self.platform} ({socket.gethostname()})")
        return self

    def stop(self) -> None:
        self._stop.set()


if __name__ == "__main__":
    url = os.environ.get("MONITOR_URL", "http://127.0.0.1:9099")
    aid = os.environ.get("AGENT_ID", "cloud-worker-1")
    tok = os.environ.get("MONITOR_TOKEN", "")
    rep = CloudAgentReporter(url, aid, tok).start(interval_sec=5.0)
    print(f"Reporting telemetry for {aid} ({rep.platform}) -> {url} (Ctrl+C to stop)")
    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        rep.stop()
