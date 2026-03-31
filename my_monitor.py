import serial
import time

PORT = "/dev/ttyACM0"
BAUD = 115200

s = serial.Serial(PORT, BAUD, timeout=1)
print(f"--- 监视器已开启 {PORT} @ {BAUD} ---")
print("--- Ctrl+C 退出 ---\n")

try:
    while True:
        line = s.readline()
        if line:
            ts = time.strftime("%H:%M:%S")
            print(f"[{ts}] {line.decode(errors='replace').strip()}")
except KeyboardInterrupt:
    pass
finally:
    s.close()
    import os
    os.system("stty sane")
    print("\n--- 已退出 ---")
