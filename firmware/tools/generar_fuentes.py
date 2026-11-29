"""Genera las fuentes del firmware a partir de la TTF VCR OSD Mono.

Uso (desde firmware/):  python tools/generar_fuentes.py
Salida: src/ui/fonts/vcr_*.h  (formato VLW de TFT_eSPI, para tft.loadFont(array))

VCR OSD Mono es una fuente de píxeles: 1 píxel de la fuente = 100 unidades
(2048 por em). Con tamaño 20.48*k cada píxel de la fuente cae en k×k píxeles
de pantalla exactos, así que se umbraliza a 0/255 para que quede nítida.
Requiere Pillow >= 10.1 (tamaños fraccionarios).
"""
import io
import struct
import zipfile
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

RAIZ = Path(__file__).resolve().parents[1]          # firmware/
ZIP = RAIZ.parent / "docs" / "vcr_osd_mono.zip"
TTF = "VCR_OSD_MONO_1.001.ttf"
SALIDA = RAIZ / "src" / "ui" / "fonts"

TEXTO = "".join(chr(c) for c in range(32, 127)) + "áéíóúÁÉÍÓÚñÑüÜ¿¡ºª·"

# nombre -> (escala en píxeles de pantalla por píxel de fuente, glifos)
FUENTES = {
    "vcr_x1": (1, TEXTO),     # texto pequeño (12 px de avance)
    "vcr_x2": (2, TEXTO),     # títulos (24 px de avance)
    "vcr_x4": (4, "MP3D"),    # logo (48 px de avance)
}


def vlw(font: ImageFont.FreeTypeFont, glifos: str) -> bytes:
    """Construye un archivo VLW (big-endian) como el de Processing."""
    ascent, descent = font.getmetrics()
    cabeceras, bitmaps = [], []
    for ch in dict.fromkeys(glifos):                 # sin repetidos, en orden
        x0, y0, x1, y1 = font.getbbox(ch, anchor="ls")
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        avance = round(font.getlength(ch))
        if w and h:
            img = Image.new("L", (w, h), 0)
            ImageDraw.Draw(img).text((-x0, -y0), ch, font=font, fill=255, anchor="ls")
            datos = bytes(255 if p >= 128 else 0 for p in img.tobytes())
        else:
            datos = b""
        # unicode, alto, ancho, avance, dY (sobre la línea base), dX, relleno
        cabeceras.append(struct.pack(">7i", ord(ch), h, w, avance, -y0, x0, 0))
        bitmaps.append(datos)
    n = len(cabeceras)
    cab = struct.pack(">6i", n, 11, ascent + descent, 0, ascent, descent)
    return cab + b"".join(cabeceras) + b"".join(bitmaps)


def a_cabecera_c(nombre: str, datos: bytes, escala: int, glifos: str) -> str:
    filas = [", ".join(f"0x{b:02X}" for b in datos[i:i + 16])
             for i in range(0, len(datos), 16)]
    return (
        "// Generado por tools/generar_fuentes.py — no editar a mano\n"
        f"// VCR OSD Mono x{escala}, {len(set(glifos))} glifos, {len(datos)} bytes\n"
        "#pragma once\n#include <Arduino.h>\n\n"
        f"const uint8_t {nombre}[] PROGMEM = {{\n  " + ",\n  ".join(filas) + "\n};\n"
    )


def main():
    ttf = zipfile.ZipFile(ZIP).read(TTF)
    SALIDA.mkdir(parents=True, exist_ok=True)
    for nombre, (escala, glifos) in FUENTES.items():
        font = ImageFont.truetype(io.BytesIO(ttf), 20.48 * escala)
        datos = vlw(font, glifos)
        (SALIDA / f"{nombre}.h").write_text(
            a_cabecera_c(nombre, datos, escala, glifos), encoding="utf-8")
        print(f"{nombre}.h: {len(datos)} bytes")


if __name__ == "__main__":
    main()
