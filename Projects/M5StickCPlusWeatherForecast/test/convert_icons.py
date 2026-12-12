from PIL import Image
import os

# 変換対象のファイル名とC配列の変数名
icons = {
    "sunny.jpg": "icon_sun",
    "cloudy.jpg": "icon_cloud",
    "rainy.jpg": "icon_rain",
    "snowy.jpg": "icon_snow"
}

SIZE = (80, 80)
OUTPUT_FILE = "weather_icons.h"

def rgb888_to_rgb565(r, g, b):
    # RGB888を16ビットのRGB565に変換
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)

with open(OUTPUT_FILE, "w", encoding="utf-8") as f:
    f.write("#pragma once\n")
    f.write("#include <pgmspace.h>\n\n")

    for filename, var_name in icons.items():
        if not os.path.exists(filename):
            print(f"スキップ: {filename} が見つかりません")
            continue

        # 画像を開いてRGB変換＆80x80に高品質リサイズ
        img = Image.open(filename).convert("RGB")
        img = img.resize(SIZE, Image.Resampling.LANCZOS)

        f.write(f"// {filename} (80x80 RGB565)\n")
        f.write(f"const uint16_t {var_name}[6400] PROGMEM = {{\n  ")

        pixels = list(img.getdata())
        hex_values = []
        for i, (r, g, b) in enumerate(pixels):
            rgb565 = rgb888_to_rgb565(r, g, b)
            hex_values.append(f"0x{rgb565:04X}")

        # 16ピクセルごとに改行して整形
        for i in range(0, len(hex_values), 16):
            line = ", ".join(hex_values[i:i+16])
            f.write(line + (",\n  " if i + 16 < len(hex_values) else "\n"))

        f.write("};\n\n")
        print(f"変換完了: {filename} -> {var_name}")

print(f"\n出力完了: {OUTPUT_FILE}")
