#!/bin/bash
# Lanza la sintonizacion de NSGA-II con ParamILS sobre las instancias de la ronda 3.
#
#   ./lanzar_paramils.sh <carpeta de ParamILS> prueba          corrida corta en pantalla (15 ejecuciones) para verificar
#   ./lanzar_paramils.sh <carpeta de ParamILS> [corridas] [maxEvals]
#                                                              corridas independientes en segundo plano (por defecto 4 x 2500)
#   ./lanzar_paramils.sh <carpeta de ParamILS> estado          incumbente actual de cada corrida
#
# Cada corrida de ParamILS es un proceso de un solo nucleo. Con 2500 ejecuciones de NSGA-II
# (200.000 evaluaciones cada una, unos 8 s en promedio) dura cerca de 6 horas.
# Variables: RUN_OBJ (por defecto qual), EVALS (por defecto 200000), VALIDN (por defecto 70).
PILS=${1:?falta la carpeta donde se descomprimio ParamILS}
PILS="$(cd "$PILS" && pwd)" || exit 1
DIR="$(cd "$(dirname "$0")" && pwd)"
RB=$(ls "$PILS"/param_ils_*run*.rb 2>/dev/null | head -1)
[ -n "$RB" ] || { echo "no encuentro param_ils_*run*.rb en $PILS"; exit 1; }
[ -x "$DIR/../nsga2" ] || { echo "falta compilar: (cd $DIR/.. && make)"; exit 1; }
[ -s "$DIR/instancias_train_r3.txt" ] || { echo "faltan las listas: python3 $DIR/prepara_listas_r3.py ~/experimentos/Instancias"; exit 1; }
OUT="$DIR/salida_r3"; mkdir -p "$OUT"
ESC="$DIR/scenario_r3.txt"
cat > "$ESC" <<FIN
algo = $DIR/nsga2_wrapper.sh
execdir = $DIR
deterministic = 0
run_obj = ${RUN_OBJ:-qual}
overall_obj = mean
cutoff_time = 600
cutoff_length = max
tunerTimeout = 39600
paramfile = $DIR/params.txt
outdir = $OUT
instance_file = $DIR/instancias_train_r3.txt
test_instance_file = $DIR/instancias_test_r3.txt
FIN

case "$2" in
prueba)
  cd "$PILS" && ruby -I . "$RB" -numRun 99 -scenariofile "$ESC" -validN 2 -pruning 0 -approach focused -maxEvals 15 -userunlog 1
  ;;
estado)
  for f in "$OUT"/paramils_run*.out; do
    echo "== $(basename $f): $(grep -c 'Result for ParamILS\|New Incumbent' $f) lineas de avance"
    grep "New Incumbent" "$f" | tail -1
  done
  ps -u $USER -o pid,etime,cmd | grep "[p]aram_ils" | cut -c1-120
  ;;
*)
  N=${2:-4}; MAXE=${3:-2500}
  for i in $(seq 0 $((N-1))); do
    ( cd "$PILS" && nohup ruby -I . "$RB" -numRun $i -scenariofile "$ESC" -validN ${VALIDN:-70} -pruning 0 -approach focused -maxEvals $MAXE -userunlog 1 > "$OUT/paramils_run$i.out" 2>&1 & )
    echo "lanzada corrida $i -> $OUT/paramils_run$i.out"
    sleep 2
  done
  ;;
esac
