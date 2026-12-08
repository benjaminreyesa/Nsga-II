# -*- coding: utf-8 -*-
"""Evalua una o mas configuraciones de NSGA-II sobre las listas de ParamILS, con el mismo costo
que ve ParamILS (1 - HV/HV de referencia; 200.000 evaluaciones). Sirve para medir la
configuracion por defecto antes de sintonizar y para validar la sintonizada despues.

Uso:  python3 evalua_config.py <salida.csv> <semillas> <nombre>="<args>" [<nombre>="<args>" ...]
 ej.: python3 evalua_config.py base_r3.csv 5 defecto="--pop 200" reparacion="--pop 200 --repini 1"
Los parametros que no se indican usan el valor por defecto del programa."""
import csv, os, subprocess, sys, statistics
from concurrent.futures import ThreadPoolExecutor

AQUI = os.path.dirname(os.path.abspath(__file__))
BIN = os.path.join(AQUI, "..", "nsga2.exe" if os.name == "nt" else "nsga2")
EVALS = os.environ.get("EVALS", "200000")
HILOS = int(os.environ.get("HILOS", "3"))

def lista(nombre, conjunto):
    return [(conjunto,) + tuple(l.split()) for l in open(os.path.join(AQUI, nombre)) if l.strip()]

def corre(t):
    conf, args, conjunto, dat, ref, sem = t
    out = subprocess.run([BIN, "--instancias", dat, "--ref", ref, "--semilla", str(sem), "--evals", EVALS] + args.split(), capture_output=True, text=True).stdout
    linea = [l for l in out.splitlines() if l.startswith("Result for ParamILS")][0]
    campos = [x.strip() for x in linea.split(":")[1].split(",")]
    inst = os.path.basename(ref)[len("frente_ref_"):-4]
    return [conf, conjunto, inst, sem, float(campos[3]), float(campos[1])]

if __name__ == "__main__":
    salida, nsem = sys.argv[1], int(sys.argv[2])
    confs = [a.split("=", 1) for a in sys.argv[3:]]
    inst = lista("instancias_train_r3.txt", "train") + lista("instancias_test_r3.txt", "test")
    tareas = [(c, a, conj, dat, ref, s) for c, a in confs for conj, dat, ref in inst for s in range(1, nsem + 1)]
    with ThreadPoolExecutor(HILOS) as ex: filas = list(ex.map(corre, tareas))
    with open(os.path.join(AQUI, salida), "w", newline="") as f:
        w = csv.writer(f); w.writerow(["config", "conjunto", "instancia", "semilla", "costo", "tiempo_s"]); w.writerows(filas)
    for c, _ in confs:
        for conj in ("train", "test"):
            v = [r[4] for r in filas if r[0] == c and r[1] == conj]
            t = [r[5] for r in filas if r[0] == c and r[1] == conj]
            print("%-14s %-5s n=%3d  costo medio %.4f  mediana %.4f  | %.1f s por corrida" % (c, conj, len(v), statistics.mean(v), statistics.median(v), statistics.mean(t)))
