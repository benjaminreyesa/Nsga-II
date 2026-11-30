#!/bin/bash
# Ronda 3 de NSGA-II: las dos carpetas de turno, configuraciones 100x250 y 200x1000,
# sin reparar y reparando la poblacion inicial, con traza de infactibilidad por generacion.
# Ocho colas seguidas en un solo proceso (unas 4 horas en total).
# Uso (desde ~/Nsga-II):   nohup ./lanzar_ronda3.sh > ronda3.log 2>&1 &
# Seguimiento:             tail -f ~/Nsga-II/ronda3.log
cd "$(dirname "$0")" || exit 1
I=${INSTANCIAS:-$HOME/experimentos/Instancias/ronda3}
run() {  # carpeta pop gen repini
  out=resultados_r3_$1_$2x$3_rep$4
  echo "[$(date '+%F %T')] inicio $out"
  NSGA_EXTRA="--traza 1 --repini $4" ./correr_cola.sh "$I/$1" 10 $2 $3 "$out" > "$out.log" 2>&1
  echo "[$(date '+%F %T')] fin    $out"
}
for cfg in "100 250" "200 1000"; do
  for t in T7 T3x1.5; do
    for rep in 0 1; do run $t $cfg $rep; done
  done
done
echo "[$(date '+%F %T')] RONDA 3 NSGA-II TERMINADA"
