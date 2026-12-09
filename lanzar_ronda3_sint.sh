#!/bin/bash
# Ronda 3 de NSGA-II con la configuracion sintonizada por ParamILS (corrida 3, 8 de diciembre de 2026):
#   pop 200, 1000 generaciones (200.000 evaluaciones, igual que las colas 200x1000 de la ronda 3),
#   pcross 0.7, pmut 1.0, pox 0.5, fsem 0.3, wlocal 2, reparacion de la poblacion inicial.
# Dos colas seguidas en un solo proceso (turno 7 h y turno 3 h x1,5), 10 semillas, con traza de
# infactibilidad. Unas 3 horas en total. Las instancias con resultados se saltan, asi que se puede relanzar.
# Uso (desde ~/Nsga-II):   nohup bash lanzar_ronda3_sint.sh > ronda3_sint.log 2>&1 &
# Seguimiento:             cat ~/Nsga-II/ronda3_sint.log
cd "$(dirname "$0")" || exit 1
I=${INSTANCIAS:-$HOME/experimentos/Instancias/ronda3}
SINT="--pcross 0.7 --pmut 1.0 --pox 0.5 --fsem 0.3 --wlocal 2 --repini 1"
for t in T7 T3x1.5; do
  out=resultados_r3_${t}_200x1000_sint
  echo "[$(date '+%F %T')] inicio $out"
  NSGA_EXTRA="--traza 1 $SINT" bash ./correr_cola.sh "$I/$t" 10 200 1000 "$out" > "$out.log" 2>&1
  echo "[$(date '+%F %T')] fin    $out"
done
echo "[$(date '+%F %T')] RONDA 3 SINTONIZADA TERMINADA"
