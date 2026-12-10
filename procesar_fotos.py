import os
from PIL import Image

CARPETA_ENTRADA = "capturas_raw"
CARPETA_SALIDA = "assets/lugares"
ARCHIVO_TXT = "lugares.txt"

ANCHO_OBJ = 1280
ALTO_OBJ = 720
RATIO_OBJ = ANCHO_OBJ / ALTO_OBJ

os.makedirs(CARPETA_SALIDA, exist_ok=True)

extensiones = (".png", ".jpg", ".jpeg", ".webp", ".bmp")
archivos = sorted([f for f in os.listdir(CARPETA_ENTRADA) if f.lower().endswith(extensiones)])

with open(ARCHIVO_TXT, "w", encoding="utf-8") as txt:
    # ID|Nombre|Estado|Pista|Ruta|X|Y
    for idx, nombre_orig in enumerate(archivos):
        ruta_in = os.path.join(CARPETA_ENTRADA, nombre_orig)
        with Image.open(ruta_in) as img:
            img = img.convert("RGB")
            w, h = img.size
            ratio_actual = w / h

            # Recorte centrado a 16:9 
            if ratio_actual > RATIO_OBJ:
                nuevo_w = int(h * RATIO_OBJ)
                offset_x = (w - nuevo_w) // 2
                img = img.crop((offset_x, 0, offset_x + nuevo_w, h))
            elif ratio_actual < RATIO_OBJ:
                nuevo_h = int(w / RATIO_OBJ)
                offset_y = (h - nuevo_h) // 2
                img = img.crop((0, offset_y, w, offset_y + nuevo_h))

            img = img.resize((ANCHO_OBJ, ALTO_OBJ), Image.Resampling.LANCZOS)

            nombre_nuevo = f"{idx:03d}.jpg"
            ruta_out = os.path.join(CARPETA_SALIDA, nombre_nuevo)
            img.save(ruta_out, "JPEG", quality=82, optimize=True)

        guia = os.path.splitext(nombre_orig)[0]
        txt.write(f"{idx}|NOMBRE_AQUI ({guia})|ESTADO_AQUI|PISTA_AQUI|assets/lugares/{nombre_nuevo}|0|0\n")

print(f"Listo: {len(archivos)} imágenes optimizadas en '{CARPETA_SALIDA}/' y plantilla '{ARCHIVO_TXT}' creada.")