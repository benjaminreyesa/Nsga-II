# -*- coding: utf-8 -*-
"""Piloto de sensibilidad: cambia un parametro a la vez respecto de la configuracion por
defecto y mide el costo (1 - HV/HV_ref) en unas pocas instancias y semillas. No reemplaza a
ParamILS; sirve para ver si los parametros importan antes de sintonizar.
Uso: python piloto_sensibilidad.py [evaluaciones] [semillas]"""
import csv, os, re, statistics, subprocess, sys
AQUI = os.path.dirname(os.path.abspath(__file__))
EVALS = sys.argv[1] if len(sys.argv) > 1 else "200000"
NSEM = int(sys.argv[2]) if len(sys.argv) > 2 else 3
BASE = dict(pop=200, pcross=0.9, pmut=0.3, pox=0.5, fsem=0.15, wlocal=1)
VARIANTES = [("defecto", {}), ("pop=100", dict(pop=100)), ("pop=400", dict(pop=400)), ("pmut=0.7", dict(pmut=0.7)),
             ("pcross=0.7", dict(pcross=0.7)), ("pox=0.25", dict(pox=0.25)), ("pox=0.75", dict(pox=0.75)),
             ("fsem=0.05", dict(fsem=0.05)), ("wlocal=4", dict(wlocal=4)), ("pmut=0.7,wlocal=4", dict(pmut=0.7, wlocal=4))]
lineas = [l.split() for l in open(os.path.join(AQUI, "instancias_train.txt")) if l.strip()]
elegidas = [l for l in lineas if any(k in l[0] for k in ("p30_d3_d7_p0.10_h0.2_s129", "p30_d3_d1_p0.65_h0.2_s129", "p30_d3_d7_p0.10_h0.0_T3x1.5", "p30_d3_d3_p0.30_h0.2_T3x1.5"))]
exe = os.path.join(AQUI, "..", "nsga2.exe" if os.name == "nt" else "nsga2")
filas = []
for nombre, cambio in VARIANTES:
    p = dict(BASE); p.update(cambio); costos = []
    for dat, ref in elegidas:
        for s in range(1, NSEM + 1):
            cmd = [exe, "--instancias", dat, "--ref", ref, "--semilla", str(s), "--evals", EVALS]
            for k, v in p.items(): cmd += ["--" + k, str(v)]
            out = subprocess.run(cmd, capture_output=True, text=True).stdout
            c = float(re.search(r"Result for ParamILS: SAT, [\d.]+, \d+, ([-\d.]+),", out).group(1))
            costos.append(c); filas.append([nombre, os.path.basename(dat)[9:-9], s, c])
    print("%-20s costo medio %.4f  mediana %.4f  peor %.4f  (n=%d)" % (nombre, statistics.mean(costos), statistics.median(costos), max(costos), len(costos)), flush=True)
with open(os.path.join(AQUI, "piloto_sensibilidad.csv"), "w", newline="") as f:
    w = csv.writer(f); w.writerow(["variante", "instancia", "semilla", "costo"]); w.writerows(filas)
