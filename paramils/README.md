# Sintonización de NSGA-II con ParamILS (borrador)

Referencia: Hutter, Hoos, Leyton-Brown y Stützle, "ParamILS: An Automatic Algorithm
Configuration Framework", JAIR 36 (2009). Sitio: https://www.cs.ubc.ca/labs/algorithms/Projects/ParamILS/

| Archivo | Qué es |
|---|---|
| `params.txt` | parámetros sintonizables, sus valores discretos y el valor por defecto |
| `nsga2_wrapper.sh` | envoltorio que ParamILS llama; traduce sus argumentos a los de `nsga2` |
| `scenario_nsga2.txt` | escenario de sintonización (borrador; confirmar opciones con la versión instalada) |
| `prepara_listas.py` | genera `instancias_train.txt` e `instancias_test.txt` (instancia + frente de referencia) |
| `referencias/` | frentes de referencia de Gurobi (turno de 7 h y turno de 3 h ×1,5) |
| `piloto_sensibilidad.py` | piloto: cambia un parámetro a la vez y mide el costo |

Costo de una corrida (lo que ParamILS minimiza): `1 − HV(frente) / HV(referencia)`, con el
rango y el punto de referencia fijados por el frente de referencia. Sin soluciones
factibles: `1 + min(1, violación mínima)`. Presupuesto fijo en evaluaciones (`EVALS`,
200.000 por defecto): generaciones = evaluaciones / población.

Una corrida suelta:

    ./nsga2 --instancias X.dat --ref paramils/referencias/frente_ref_....csv --semilla 1 --pop 200 --evals 200000

Pasos en el servidor (pendiente): instalar ParamILS 2.3.8 (requiere Ruby), `make`,
`python3 paramils/prepara_listas.py ~/experimentos/Instancias`, y lanzar ParamILS con
`scenario_nsga2.txt` desactivando la poda (`-pruning 0`), porque el objetivo es calidad y no
tiempo de ejecución.

## Primera sintonización con la ronda 3

| Archivo | Qué es |
|---|---|
| `referencias_r3/` | 19 frentes de Gurobi de la ronda 3 con las 13 resoluciones con solución |
| `prepara_listas_r3.py` | listas de la ronda 3: entrenamiento = casos 1 a 3 (12 instancias), prueba = casos 4 y 5 (7) |
| `lanzar_paramils.sh` | escribe el escenario con rutas absolutas y lanza ParamILS (`prueba`, corridas en segundo plano, `estado`) |
| `evalua_config.py` | mide una configuración con el mismo costo que ve ParamILS, para comparar antes y después |

Diseño: FocusedILS, costo medio `1 − HV/HV de Gurobi` sobre las instancias de entrenamiento,
200.000 evaluaciones por ejecución, poda desactivada (`-pruning 0`), 4 corridas independientes
(`-numRun 0..3`) de 2.500 ejecuciones cada una. `params.txt` incluye la reparación inicial (`repini`).

    python3 paramils/prepara_listas_r3.py ~/experimentos/Instancias
    ./paramils/lanzar_paramils.sh ~/paramils2.3.8 prueba
    ./paramils/lanzar_paramils.sh ~/paramils2.3.8
    ./paramils/lanzar_paramils.sh ~/paramils2.3.8 estado
