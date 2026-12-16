"""Genera docs/calibracion-a4.svg: plantilla 1:1 de la pose de referencia para calibrar en el suelo.
Contorno del cuerpo visto desde arriba, diagonal de cada pata y circulo donde pisa cada pie.
Uso: python3 scripts/plantilla.py [medida]
Si la impresora encoge la hoja, `medida` son los mm que mide impresa la regla de 50: se agranda para compensar."""
import os
import sys

AQUI = os.path.dirname(__file__)
ESCALA = 50 / float(sys.argv[1]) if len(sys.argv) > 1 else 1
CADERA, MUSLO = 27.5, 55.0  # como en lib/Aranya/src/Cinematica.h
EJE_LADO, EJE_DELANTE = 35.0, 35.3  # ejes de las caderas sobre la placa de scripts/cuerpo.txt
CX, CY = 105, 148.5
D = (CADERA + MUSLO) * 0.70711

s = ['<svg xmlns="http://www.w3.org/2000/svg" width="210mm" height="297mm" viewBox="0 0 210 297" '
     'font-family="Helvetica, Arial, sans-serif" font-size="3" fill="none" stroke="#000" stroke-width="0.3">',
     f'<g transform="translate({CX} {CY}) scale({ESCALA:.4f})">',
     # Placa del cuerpo, sacada del modelo 3D
     f'<path d="{open(os.path.join(AQUI, "cuerpo.txt")).read()}" stroke-width="0.2" stroke-linecap="round"/>']
for sx in (1, -1):
    for sy in (1, -1):
        ex, ey = sx * EJE_LADO, sy * EJE_DELANTE
        px, py = ex + sx * D, ey + sy * D
        s.append(f'<circle cx="{ex}" cy="{ey}" r="2.5" stroke-width="0.6"/>')
        s.append(f'<path d="M{ex} {ey}L{px:.2f} {py:.2f}" stroke-width="0.6"/>')
        s.append(f'<circle cx="{px:.2f}" cy="{py:.2f}" r="4"/>')
        s.append(f'<path d="M{px - 4:.2f} {py:.2f}h8M{px:.2f} {py - 4:.2f}v8"/>')
s.append('<path d="M-25 125h50M-25 123v4M25 123v4"/>')
s.append('<text x="0" y="131" text-anchor="middle" fill="#000" stroke="none">50 mm</text>')
s.append('</g></svg>')

salida = os.path.join(AQUI, '..', 'docs', 'calibracion-a4.svg')
os.makedirs(os.path.dirname(salida), exist_ok=True)
open(salida, 'w', encoding='utf-8').write('\n'.join(s))
