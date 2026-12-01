import time
import serial
import numpy as np
import matplotlib.pyplot as plt
from PIL import Image

COM_PORT = "COM5"
BAUD_RATE = 115200

WIDTH = 160
HEIGHT = 120
TOTAL_PIXELS = WIDTH * HEIGHT


def receive_image():
    try:
        ser = serial.Serial(COM_PORT, BAUD_RATE, timeout=10)
        print(f"Connected to {COM_PORT}. Waiting for 'START_IMAGE'...")

        while True:
            line = ser.readline().decode("utf-8", errors="ignore").strip()
            if line == "START_IMAGE":
                print("START_IMAGE received! Capturing pixels...")
                t_uart_start = time.perf_counter()
                break
            elif line:
                print(f"[FPGA] {line}")

        pixels = []
        while len(pixels) < TOTAL_PIXELS:
            line = ser.readline().decode("utf-8", errors="ignore").strip()
            if line.isdigit():
                pixels.append(int(line))

        t_uart_end = time.perf_counter()
        uart_time = t_uart_end - t_uart_start
        print(f"All pixels received! (PC measured UART time: {uart_time:.4f} s)")

        ser.timeout = 0.5
        while True:
            line = ser.readline().decode("utf-8", errors="ignore").strip()
            if not line:
                break
            if line != "END_IMAGE":
                print(f"[FPGA] {line}")

        ser.close()

        img_array = np.array(pixels, dtype=np.uint8).reshape((HEIGHT, WIDTH))

        output_img = Image.fromarray(img_array)
        output_img.save("sobel_output.png")
        print("Image saved as 'sobel_output.png'!")

        plt.figure(figsize=(6, 5))
        plt.imshow(img_array, cmap="gray")
        plt.title("Sobel Output (160x120)")
        plt.axis("off")
        plt.show()

    except Exception as e:
        print(f"Error: {e}")


if __name__ == "__main__":
    receive_image()