#!/usr/bin/env python3
"""Erzeugt alle Icon- und Logo-Dateien von PIHKX aus einer SVG-Vorlage.

Aufruf (im Projektordner):
    python3 tools/erzeuge_icons.py [a|b|c]      # Standard: c (Tacho)

Gibt es zur Variante eine Datei pihkx-<v>-klein.svg (ohne Schriftzug), wird sie
für kleine Größen (bis 48 px), die Installer-Bilder und die Wortmarke benutzt.

Benötigt: Python 3, Pillow, Playwright mit Chromium/Chrome (rendert die SVG).
Erzeugt:
    resources/pihkx.svg            gewählte Vorlage (macOS-Stil mit Rand und Schatten)
    resources/pihkx.icns           macOS-App-Icon (16 … 1024 px)
    resources/pihkx.ico            Windows-App-Icon (16 … 256 px, randlos)
    resources/pihkx-256.png        Fenstersymbol (Windows/Linux)
    windows/wizard-gross-*.bmp     Inno Setup: Bild links auf der Willkommensseite (100 %/200 %)
    windows/wizard-klein-*.bmp     Inno Setup: kleines Bild oben rechts (100 %/200 %)
    docs/bilder/pihkx-logo.(png|pdf)       Logo für die Doku
    docs/bilder/pihkx-wortmarke.(png|pdf)  Logo mit Schriftzug für die Doku
"""
import asyncio
import os
import re
import shutil
import sys
import tempfile

from PIL import Image
from playwright.async_api import async_playwright

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CHROME = shutil.which("google-chrome") or shutil.which("chromium") or None


def randlos(svg: str) -> str:
    """macOS-Vorlage -> randlose Fassung (ohne Schatten, Ecken etwas kleiner)."""
    svg = svg.replace('viewBox="0 0 1024 1024"', 'viewBox="100 100 824 824"')
    svg = re.sub(r' filter="url\(#sd\)"', "", svg)
    svg = svg.replace('rx="185"', 'rx="150"')
    return svg


async def rendere(seite, html: str, breite: int, hoehe: int, pfad: str, pdf: bool = False):
    with tempfile.NamedTemporaryFile("w", suffix=".html", delete=False, encoding="utf-8") as f:
        f.write(html)
        datei = f.name
    await seite.set_viewport_size({"width": breite, "height": hoehe})
    await seite.goto("file://" + datei)
    await seite.wait_for_timeout(150)
    if pdf:
        await seite.pdf(path=pfad, width=f"{breite}px", height=f"{hoehe}px", print_background=True,
                        margin={"top": "0", "bottom": "0", "left": "0", "right": "0"})
    else:
        await seite.screenshot(path=pfad, omit_background=True)
    os.unlink(datei)


def seite_svg(svg: str, groesse: int) -> str:
    return (f'<html><body style="margin:0;background:transparent">'
            f'<div style="width:{groesse}px;height:{groesse}px">'
            + svg.replace("<svg ", f'<svg width="{groesse}" height="{groesse}" ', 1)
            + "</div></body></html>")


async def main(variante: str):
    vorlage = os.path.join(WURZEL, "resources", "logo", f"pihkx-{variante}.svg")
    svg = open(vorlage, encoding="utf-8").read()
    svg_rand = randlos(svg)
    klein_pfad = os.path.join(WURZEL, "resources", "logo", f"pihkx-{variante}-klein.svg")
    svg_k = open(klein_pfad, encoding="utf-8").read() if os.path.exists(klein_pfad) else svg
    svg_k_rand = randlos(svg_k)
    res = os.path.join(WURZEL, "resources")
    win = os.path.join(WURZEL, "windows")
    bilder = os.path.join(WURZEL, "docs", "bilder")
    os.makedirs(bilder, exist_ok=True)
    shutil.copy(vorlage, os.path.join(res, "pihkx.svg"))
    tmp = tempfile.mkdtemp()

    async with async_playwright() as p:
        browser = await p.chromium.launch(executable_path=CHROME) if CHROME else await p.chromium.launch()
        seite = await browser.new_page()

        # macOS: icns aus 1024er Rendering
        mac1024 = os.path.join(tmp, "mac1024.png")
        await rendere(seite, seite_svg(svg, 1024), 1024, 1024, mac1024)
        kleine = []
        for g in (16, 32, 64):
            pfad = os.path.join(tmp, f"mac{g}.png")
            await rendere(seite, seite_svg(svg_k if g <= 32 else svg, g), g, g, pfad)
            kleine.append(Image.open(pfad).convert("RGBA"))
        Image.open(mac1024).save(os.path.join(res, "pihkx.icns"), append_images=kleine)

        # Windows: ico aus randlosen Renderings je Größe (schärfer als Herunterskalieren)
        groessen = [16, 24, 32, 48, 64, 128, 256]
        bilder_ico = []
        for g in groessen:
            pfad = os.path.join(tmp, f"win{g}.png")
            await rendere(seite, seite_svg(svg_k_rand if g <= 48 else svg_rand, g), g, g, pfad)
            bilder_ico.append(Image.open(pfad).convert("RGBA"))
        bilder_ico[-1].save(os.path.join(res, "pihkx.ico"), sizes=[(g, g) for g in groessen],
                            append_images=bilder_ico[:-1])
        shutil.copy(os.path.join(tmp, "win256.png"), os.path.join(res, "pihkx-256.png"))

        # Inno Setup: großes Bild links (164x314) und kleines Bild (55x55), je 100 % und 200 %
        for faktor, name in ((1, "100"), (2, "200")):
            b, h = 164 * faktor, 314 * faktor
            icon = 112 * faktor
            html = (f'<html><body style="margin:0;width:{b}px;height:{h}px;'
                    f'background:linear-gradient(#ffffff,#e3e9f5);font-family:Inter,DejaVu Sans,sans-serif;'
                    f'display:flex;flex-direction:column;align-items:center">'
                    f'<div style="margin-top:{54*faktor}px;width:{icon}px;height:{icon}px">'
                    + svg_k_rand.replace("<svg ", f'<svg width="{icon}" height="{icon}" ', 1)
                    + f'</div><div style="color:#0f2560;font-weight:800;font-size:{30*faktor}px;'
                    f'letter-spacing:{2*faktor}px;margin-top:{18*faktor}px">PIHKX</div>'
                    f'<div style="color:#4a5568;font-size:{11*faktor}px;margin-top:{4*faktor}px;text-align:center;'
                    f'line-height:1.3">IHK-Abschlussprüfung<br>Fachinformatiker/-in</div></body></html>')
            pfad = os.path.join(tmp, f"gross{name}.png")
            await rendere(seite, html, b, h, pfad)
            Image.open(pfad).convert("RGB").save(os.path.join(win, f"wizard-gross-{name}.bmp"))

            k = 55 * faktor
            pfad = os.path.join(tmp, f"klein{name}.png")
            html = (f'<html><body style="margin:0;background:#fff;width:{k}px;height:{k}px">'
                    + svg_k.replace("<svg ", f'<svg width="{k}" height="{k}" ', 1) + "</body></html>")
            await rendere(seite, html, k, k, pfad)
            Image.open(pfad).convert("RGB").save(os.path.join(win, f"wizard-klein-{name}.bmp"))

        # Doku: Logo und Wortmarke als PNG (Raster) und PDF (Vektor, für LaTeX)
        await rendere(seite, seite_svg(svg, 1024), 1024, 1024, os.path.join(bilder, "pihkx-logo.png"))
        await rendere(seite, seite_svg(svg, 512), 512, 512, os.path.join(bilder, "pihkx-logo.pdf"), pdf=True)
        wort = ('<html><body style="margin:0;background:transparent;font-family:Inter,DejaVu Sans,sans-serif">'
                '<div style="display:flex;align-items:center;gap:36px;width:1400px;height:420px;padding:0 20px;box-sizing:border-box">'
                + svg_k.replace("<svg ", '<svg width="400" height="400" ', 1)
                + '<div><div style="font-size:170px;font-weight:800;color:#0a1f78;letter-spacing:6px;line-height:1">'
                  'PIHK<span style="color:#2f9e55">X</span></div>'
                  '<div style="font-size:40px;color:#4a5568;margin-top:14px">Hilfsprogramm für die IHK-Abschlussprüfung'
                  '<br>Fachinformatiker/-in</div></div></div></body></html>')
        await rendere(seite, wort, 1400, 420, os.path.join(bilder, "pihkx-wortmarke.png"))
        await rendere(seite, wort, 1400, 420, os.path.join(bilder, "pihkx-wortmarke.pdf"), pdf=True)
        await browser.close()
    shutil.rmtree(tmp)
    print(f"Icons aus Variante {variante} erzeugt.")


if __name__ == "__main__":
    variante = sys.argv[1] if len(sys.argv) > 1 else "c"
    if variante not in ("a", "b", "c"):
        sys.exit("Variante a, b oder c angeben")
    asyncio.run(main(variante))
