# -*- coding: utf-8 -*-
"""Listas de instancias de la ronda 3 para ParamILS (una por linea: <instancia.dat> <frente_ref.csv>).
Uso: python3 prepara_listas_r3.py <carpeta Instancias>     (p. ej. ~/experimentos/Instancias)

Solo entran las 19 instancias con referencia de Gurobi completa (13 de 13 resoluciones con
solucion): las 15 de turno 7 h (30 y 70 puntos) y las de 30 puntos casos 1 a 4 con turno 3 h x1,5.
Entrenamiento: casos 1, 2 y 3 (12 instancias). Prueba: casos 4 y 5 (7 instancias)."""
import glob, os, re, sys
inst = os.path.abspath(sys.argv[1]); aqui = os.path.dirname(os.path.abspath(__file__))
train, test = [], []
for ref in sorted(glob.glob(os.path.join(aqui, "referencias_r3", "frente_ref_*.csv"))):
    m = re.match(r"frente_ref_(p\d+)_(c(\d))_(h[\d.]+)_(T.+)\.csv$", os.path.basename(ref))
    p, c, caso, h, turno = m.group(1), m.group(2), int(m.group(3)), m.group(4), m.group(5)
    dat = os.path.join(inst, "ronda3", turno, "Instance_%s_%s_d3_d3_p0.10_%s_%s_s129.dat" % (p, c, h, turno))
    if not os.path.exists(dat): print("falta", dat); continue
    (train if caso <= 3 else test).append("%s %s" % (dat.replace("\\", "/"), ref.replace("\\", "/")))
open(os.path.join(aqui, "instancias_train_r3.txt"), "w", newline="\n").write("\n".join(train) + "\n")
open(os.path.join(aqui, "instancias_test_r3.txt"), "w", newline="\n").write("\n".join(test) + "\n")
print("entrenamiento:", len(train), "| prueba:", len(test))
