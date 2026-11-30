#!/bin/bash
# Envoltorio de NSGA-II para ParamILS. ParamILS lo llama como
#   nsga2_wrapper.sh <instancia> <info de la instancia> <cutoff_time> <cutoff_length> <semilla> -param valor ...
# La "info de la instancia" es la ruta del frente de referencia (segunda columna de las listas).
# Imprime la linea que ParamILS espera:  Result for ParamILS: SAT, <tiempo>, <evaluaciones>, <costo>, <semilla>
# donde costo = 1 - HV(frente)/HV(referencia)  (sin soluciones factibles: entre 1 y 2).
DIR="$(cd "$(dirname "$0")" && pwd)"
inst=$1; ref=$2; seed=$5; shift 5
args=""
while [ $# -gt 1 ]; do args="$args -$1 $2"; shift 2; done      # "-pop 200" -> "--pop 200"
exec "$DIR/../nsga2" --instancias "$inst" --ref "$ref" --semilla "$seed" --evals "${EVALS:-200000}" $args
