# -*- coding: utf-8 -*-
"""Escribe las listas de instancias para ParamILS (una por linea: <instancia.dat> <frente_ref.csv>).
Uso: python prepara_listas.py <carpeta Instancias>     (p. ej. ~/experimentos/Instancias)
Entrenamiento: instancias de 30 puntos con frente de referencia de mas de un punto, con turno
de 7 h y con turno de 3 h x1,5. Prueba: las de 50 puntos. (Propuesta a validar.)"""
import glob, os, sys
inst = os.path.abspath(sys.argv[1]); aqui = os.path.dirname(os.path.abspath(__file__))
train, test = [], []
for ref in sorted(glob.glob(os.path.join(aqui, "referencias", "frente_ref_*.csv"))):
    if sum(1 for _ in open(ref)) - 1 < 2: continue                 # frentes de un punto: el hipervolumen no informa
    base = os.path.basename(ref)[len("frente_ref_"):-4]
    if base.endswith("_T7"):
        dat = os.path.join(inst, "Instance_%s_s129.dat" % base[:-3])
    else:
        dat = os.path.join(inst, "ronda2", "B4_x1.5", "Instance_%s_s129.dat" % base)
    if not os.path.exists(dat): print("falta", dat); continue
    (train if base.startswith("p30_") else test).append("%s %s" % (dat.replace("\\", "/"), ref.replace("\\", "/")))
open(os.path.join(aqui, "instancias_train.txt"), "w").write("\n".join(train) + "\n")
open(os.path.join(aqui, "instancias_test.txt"), "w").write("\n".join(test) + "\n")
print("entrenamiento:", len(train), "| prueba:", len(test))
