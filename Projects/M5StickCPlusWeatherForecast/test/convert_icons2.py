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

def rgb888_to_rgb332(r, g, b):
    # R:上位3bit, G:中位3bit, B:下位2bit (RRRGGGBB)
    return (r & 0xE0) | ((g & 0xE0) >> 3) | (b >> 6)

with open(OUTPUT_FILE, "w", encoding="utf-8") as f:
    f.write("#pragma once\n")
    f.write("#include <pgmspace.h>\n\n")

    for filename, var_name in icons.items():
        if not os.path.exists(filename):
            print(f"スキップ: {filename} が見つかりません")
            continue

        # 画像を開いてRGB変換＆80x80にリサイズ
        img = Image.open(filename).convert("RGB")
        img = img.resize(SIZE, Image.Resampling.LANCZOS)

        # 80 * 80 * 1byte = 6400バイト
        f.write(f"// {filename} (80x80 RGB332, 1 byte/pixel)\n")
        f.write(f"const unsigned char {var_name}[6400] PROGMEM = {{\n  ")

        pixels = list(img.getdata())
        hex_values = []
        for r, g, b in pixels:
            rgb332 = rgb888_to_rgb332(r, g, b)
            hex_values.append(f"0x{rgb332:02X}")

        # 16バイト（16ピクセル）ごとに改行して整形
        for i in range(0, len(hex_values), 16):
            line = ", ".join(hex_values[i:i+16])
            f.write(line + (",\n  " if i + 16 < len(hex_values) else "\n"))

        f.write("};\n\n")
        print(f"変換完了: {filename} -> {var_name}")

print(f"\n出力完了: {OUTPUT_FILE}")
