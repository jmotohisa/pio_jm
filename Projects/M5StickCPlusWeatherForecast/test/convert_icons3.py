from PIL import Image
import os
# conver to XBM format

icons = {
    "sunny.jpg": "icon_sun",
    "cloudy.jpg": "icon_cloud",
    "rainy.jpg": "icon_rain",
    "snowy.jpg": "icon_snow"
}

SIZE = (80, 80)
OUTPUT_FILE = "weather_icons.h"

# 二値化のしきい値（0〜255）。この明るさ以上を「1（描画するピクセル）」にします
THRESHOLD = 100

# ビットの並び順（M5.Lcd.drawBitmap は通常 MSBファースト = True）
MSB_FIRST = True

with open(OUTPUT_FILE, "w", encoding="utf-8") as f:
    f.write("#pragma once\n")
    f.write("#include <pgmspace.h>\n\n")

    for filename, var_name in icons.items():
        if not os.path.exists(filename):
            print(f"スキップ: {filename} が見つかりません")
            continue

        # グレースケールに変換して 80x80 にリサイズ
        img = Image.open(filename).convert("L")
        img = img.resize(SIZE, Image.Resampling.LANCZOS)

        # 80 * 80 / 8 = 800バイト
        f.write(f"// {filename} (80x80 1-bit monochrome, 800 bytes)\n")
        f.write(f"const unsigned char {var_name}[800] PROGMEM = {{\n  ")

        byte_values = []
        for y in range(SIZE[1]):
            for x_byte in range(0, SIZE[0], 8):
                byte = 0
                for bit in range(8):
                    pixel_val = img.getpixel((x_byte + bit, y))
                    if pixel_val >= THRESHOLD:
                        if MSB_FIRST:
                            byte |= (1 << (7 - bit)) # 左のピクセルが上位ビット
                        else:
                            byte |= (1 << bit)       # 左のピクセルが下位ビット
                byte_values.append(f"0x{byte:02X}")

        # 10バイト（1行＝80ピクセル分）ごとに改行して整形
        for i in range(0, len(byte_values), 10):
            line = ", ".join(byte_values[i:i+10])
            f.write(line + (",\n  " if i + 10 < len(byte_values) else "\n"))

        f.write("};\n\n")
        print(f"変換完了: {filename} -> {var_name}")

print(f"\n出力完了: {OUTPUT_FILE}")
