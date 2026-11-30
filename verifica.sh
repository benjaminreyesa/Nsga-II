#!/bin/bash
# Compila y verifica que los valores por defecto reproducen bit a bit frentes guardados.
# Uso (desde nsga2_cpp, en el equipo local):  bash verifica.sh
cd "$(dirname "$0")" || exit 1
(mingw32-make 2>&1 || make 2>&1) | tail -3
I=../AMPL/experimentos/Generador_instancias_y_data/Instancias
A=Instance_p30_d3_d7_p0.10_h0.2_s129
B=Instance_p30_d3_d3_p0.30_h0.2_T3x1.5_s129
C=Instance_p100_d3_d7_p0.02_h0.2_s129
./nsga2 --instancias $I/$A.dat,$I/ronda2/B4_x1.5/$B.dat,$I/$C.dat --semillas 3 --pop 100 --gen 250 > /dev/null
ok=0; mal=0
for s in 1 2 3; do
  for par in "$A resultados_cola" "$B ronda2/resultados_B4_x1.5_100x250" "$C resultados_cola"; do
    set -- $par
    f=frente_$1_semilla0$s.csv
    if diff -q --strip-trailing-cr resultados/$f $2/$1/$f > /dev/null; then ok=$((ok+1)); else mal=$((mal+1)); echo "DISTINTO $f"; fi
  done
done
echo "frentes identicos: $ok ; distintos: $mal"
rm -f resultados/frente_Instance_* resultados/traza_Instance_* resultados/resumen_*.csv
