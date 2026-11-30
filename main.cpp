// Experimentos NSGA-II (version C++).
// Corre NSGA-II con varias semillas sobre los casos de prueba, construye el
// frente agregado y compara contra el frente exacto (solver) mediante
// hypervolume y two-set coverage. Genera CSVs en resultados/.
//
// Uso:  ./nsga2 [--rapido] [--casos A,B,C] [--pop 100] [--gen 250] [--semillas 10]
//       ./nsga2 --instancias ruta1.dat,ruta2.dat ...   (casos externos; el nombre
//                del archivo identifica el caso y no se compara con el solver)
// Parametros sintonizables: --pcross 0.9 --pmut 0.3 --pox 0.5 --fsem 0.15 --wlocal 1
// Infactibilidad: --repini 1 repara capacidad y turno en la poblacion inicial;
//                 --traza 1 escribe resultados/traza_<caso>_semillaNN.csv (una fila por generacion)
// Modo sintonizacion (una ejecucion, costo escalar para ParamILS):
//       ./nsga2 --instancias inst.dat --ref frente_ref.csv --semilla 3 --pop 200 --evals 200000

#include "nsga2.hpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <chrono>
#include <string>
#include <cstring>

struct Caso { std::string nombre, archivo; };

static std::string arg_valor(int argc, char** argv, const char* flag, const std::string& def) {
    for (int i = 1; i + 1 < argc; ++i)
        if (std::strcmp(argv[i], flag) == 0) return argv[i + 1];
    return def;
}

static std::vector<Punto> lee_frente(const std::string& ruta) {
    std::vector<Punto> fr;
    std::ifstream in(ruta);
    std::string linea;
    std::getline(in, linea);                       // encabezado
    while (std::getline(in, linea)) {
        size_t c = linea.find(',');
        if (c == std::string::npos) continue;
        fr.push_back({std::stod(linea.substr(0, c)), std::stod(linea.substr(c + 1))});
    }
    return fr;
}

static void guarda_frente(const std::string& ruta, std::vector<Punto> fr) {
    std::sort(fr.begin(), fr.end());
    std::ofstream o(ruta);
    o << "f1_costo,f2_desbalance\n";
    o << std::fixed << std::setprecision(4);
    for (auto& p : fr) o << p.first << "," << p.second << "\n";
}

int main(int argc, char** argv) {
    bool rapido = false;
    for (int i = 1; i < argc; ++i) if (std::strcmp(argv[i], "--rapido") == 0) rapido = true;
    int n_sem   = std::stoi(arg_valor(argc, argv, "--semillas", rapido ? "3" : "10"));
    int popsize = std::stoi(arg_valor(argc, argv, "--pop",      rapido ? "80" : "100"));
    int ngen    = std::stoi(arg_valor(argc, argv, "--gen",      rapido ? "120" : "250"));
    std::string sel = arg_valor(argc, argv, "--casos", "A,B,C");
    PRM.pcross    = std::stod(arg_valor(argc, argv, "--pcross", "0.9"));
    PRM.pmut      = std::stod(arg_valor(argc, argv, "--pmut",   "0.3"));
    PRM.p_ox      = std::stod(arg_valor(argc, argv, "--pox",    "0.5"));
    PRM.f_semilla = std::stod(arg_valor(argc, argv, "--fsem",   "0.15"));
    PRM.w_local   = std::stoi(arg_valor(argc, argv, "--wlocal", "1"));
    PRM.rep_ini   = std::stoi(arg_valor(argc, argv, "--repini", "0"));
    bool con_traza = arg_valor(argc, argv, "--traza", "0") == "1";
    double pcross = PRM.pcross, pmut = PRM.pmut;

    std::vector<Caso> todos = {
        {"A", "data/Instance_p30_d3_d1_p0.004_s129.dat"},
        {"B", "data/Instance_p30_d3_d1_p0.204_s762.dat"},
        {"C", "data/Instance_p30_d3_d1_p0.204_s762_3camiones.dat"},
    };
    std::vector<Caso> casos;
    std::string externas = arg_valor(argc, argv, "--instancias", "");
    if (!externas.empty()) {
        // lista de rutas separadas por coma; el caso toma el nombre del archivo sin extension
        size_t ini = 0;
        while (ini <= externas.size()) {
            size_t fin = externas.find(',', ini);
            if (fin == std::string::npos) fin = externas.size();
            std::string ruta = externas.substr(ini, fin - ini);
            if (!ruta.empty()) {
                std::string nombre = ruta.substr(ruta.find_last_of("/\\") + 1);
                if (nombre.size() > 4 && nombre.substr(nombre.size() - 4) == ".dat")
                    nombre = nombre.substr(0, nombre.size() - 4);
                casos.push_back({nombre, ruta});
            }
            ini = fin + 1;
        }
    } else {
        for (auto& c : todos) if (sel.find(c.nombre) != std::string::npos) casos.push_back(c);
    }

    // ---- modo sintonizacion: una instancia, una semilla, y un costo escalar a minimizar ----
    // costo = 1 - HV(frente)/HV(referencia), con el rango y el punto de referencia fijados
    // por el frente de referencia; sin soluciones factibles: 1 + min(1, violacion minima).
    std::string ref_csv = arg_valor(argc, argv, "--ref", "");
    if (!ref_csv.empty()) {
        if (casos.size() != 1) { std::cerr << "--ref requiere exactamente una instancia en --instancias\n"; return 1; }
        long long semilla = std::stoll(arg_valor(argc, argv, "--semilla", "1"));
        long evals = std::stol(arg_valor(argc, argv, "--evals", "0"));
        popsize -= popsize % 4;
        if (evals > 0) ngen = std::max(2, (int)(evals / popsize));   // presupuesto fijo de evaluaciones
        std::vector<Punto> R = lee_frente(ref_csv);
        Instancia inst;
        if (R.empty() || !inst.cargar(casos[0].archivo)) { std::cerr << "No pude leer la instancia o la referencia\n"; return 1; }
        RNG rng((unsigned)semilla);
        auto t0 = std::chrono::steady_clock::now();
        auto P = nsga2(inst, rng, popsize, ngen, pcross, pmut);
        auto fr = filtra_no_dominados(frente_factible(P));
        double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        double costo;
        if (fr.empty()) {
            costo = 1.0 + std::min(1.0, violacion_minima(P));
        } else {
            Punto lo, hi;
            rango_comun(R, R, lo, hi);
            Punto ref = {hi.first + 0.1 * (hi.first - lo.first + 1), hi.second + 0.1 * (hi.second - lo.second + 1)};
            costo = 1.0 - hypervolume_2d(fr, ref, lo, hi) / hypervolume_2d(R, ref, lo, hi);
        }
        std::cout << std::fixed << std::setprecision(6) << "Result for ParamILS: SAT, " << dt << ", "
                  << (long)popsize * ngen << ", " << costo << ", " << semilla << "\n";
        return 0;
    }

    // frentes exactos de referencia (casoPmulti, 11 ponderadores, AMPL/Gurobi)
    std::map<std::string,std::vector<Punto>> solver = {
        {"A", {{52900.75,162.0}}},
        {"B", {{78592.13,1843.0},{76238.18,1851.0},{75341.30,1856.0},{75047.93,1871.0},{73127.06,2077.0}}},
        {"C", {{105923.58,1.0},{96690.81,44.0},{94750.38,140.0},{73127.06,2077.0}}},
    };

    std::ofstream resumen("resultados/resumen_indicadores.csv");
    resumen << "caso,n_semillas,popsize,ngen,pts_agregado,hv_solver,hv_nsga,C_solver_nsga,C_nsga_solver,tiempo_s\n";
    std::ofstream por_semilla("resultados/resumen_semillas.csv");
    por_semilla << "caso,semilla,pts_frente,mejor_costo,mejor_desbalance,violacion_min,tiempo_s,"
                   "pob,fact_ini,fact_fin,viol_media_ini,viol_media_fin\n";
    por_semilla << std::fixed;

    std::cout << std::fixed << std::setprecision(2);
    for (auto& caso : casos) {
        Instancia inst;
        if (!inst.cargar(caso.archivo)) {
            std::cerr << "No pude leer " << caso.archivo << "\n"; return 1;
        }
        std::cout << "\n===== CASO " << caso.nombre << "  (" << caso.archivo << ") =====\n";
        std::cout << inst.resumen() << "\n";

        std::vector<std::vector<Punto>> frentes_sem;
        auto t0 = std::chrono::steady_clock::now();
        for (int s = 1; s <= n_sem; ++s) {
            auto ts0 = std::chrono::steady_clock::now();
            RNG rng((unsigned)s);
            auto P = nsga2(inst, rng, popsize, ngen, pcross, pmut);
            auto fr = filtra_no_dominados(frente_factible(P));
            double dts = std::chrono::duration<double>(std::chrono::steady_clock::now() - ts0).count();
            frentes_sem.push_back(fr);
            guarda_frente("resultados/frente_" + caso.nombre + "_semilla" +
                          (s < 10 ? "0" : "") + std::to_string(s) + ".csv", fr);
            double mc = 1e18, mb = 1e18, vmin = violacion_minima(P);
            for (auto& p : fr) { mc = std::min(mc, p.first); mb = std::min(mb, p.second); }
            std::cout << "  semilla " << std::setw(2) << s << " -> " << std::setw(2)
                      << fr.size() << " puntos";
            int n_pob = TRAZA.back().n_pob;
            int fact_ini = n_pob - TRAZA.front().n_infact, fact_fin = n_pob - TRAZA.back().n_infact;
            if (con_traza) {
                std::ofstream tz("resultados/traza_" + caso.nombre + "_semilla" + (s < 10 ? "0" : "") + std::to_string(s) + ".csv");
                tz << "gen,pob,infactibles,viol_media,viol_media_infactibles,viol_min\n" << std::setprecision(6);
                for (auto& e : TRAZA)
                    tz << e.gen << "," << e.n_pob << "," << e.n_infact << "," << e.viol_media << ","
                       << e.viol_media_inf << "," << e.viol_min << "\n";
            }
            if (fr.empty()) std::cout << " (sin factibles; violacion minima=" << std::setprecision(4) << vmin << std::setprecision(2) << ")";
            else std::cout << ", mejor costo=" << mc << ", mejor balance=" << mb;
            std::cout << ", factibles ini/fin=" << fact_ini << "/" << fact_fin << " de " << n_pob << ", " << dts << " s\n";
            por_semilla << caso.nombre << "," << s << "," << fr.size() << ","
                        << std::setprecision(2) << (fr.empty() ? 0.0 : mc) << ","
                        << (fr.empty() ? 0.0 : mb) << "," << std::setprecision(6) << vmin << ","
                        << std::setprecision(2) << dts << "," << n_pob << "," << fact_ini << "," << fact_fin << ","
                        << std::setprecision(6) << TRAZA.front().viol_media << "," << TRAZA.back().viol_media << "\n";
        }
        auto t1 = std::chrono::steady_clock::now();
        double dt = std::chrono::duration<double>(t1 - t0).count();

        auto agregado = frente_agregado(frentes_sem);
        guarda_frente("resultados/frente_" + caso.nombre + "_agregado.csv", agregado);

        // sin frente exacto de referencia (instancias externas) no hay comparacion
        if (!solver.count(caso.nombre) || agregado.empty()) {
            std::cout << "  frente agregado: " << agregado.size() << " puntos; tiempo total caso="
                      << dt << "s" << (agregado.empty() ? "  (instancia sin soluciones factibles)" : "") << "\n";
            resumen << caso.nombre << "," << n_sem << "," << popsize << "," << ngen << ","
                    << agregado.size() << ",,,,," << std::setprecision(2) << dt << "\n";
            continue;
        }

        Punto lo, hi;
        rango_comun(solver[caso.nombre], agregado, lo, hi);
        Punto ref = {hi.first + 0.1 * (hi.first - lo.first + 1),
                     hi.second + 0.1 * (hi.second - lo.second + 1)};
        double hv_s = hypervolume_2d(solver[caso.nombre], ref, lo, hi);
        double hv_n = hypervolume_2d(agregado, ref, lo, hi);
        double c_sn = two_set_coverage(solver[caso.nombre], agregado);
        double c_ns = two_set_coverage(agregado, solver[caso.nombre]);

        std::cout << "  --- indicadores ---\n";
        std::cout << "  HV solver=" << std::setprecision(4) << hv_s
                  << "   HV NSGA-II=" << hv_n << std::setprecision(2) << "\n";
        std::cout << "  C(solver,NSGA)=" << c_sn << "   C(NSGA,solver)=" << c_ns << "\n";
        std::cout << "  tiempo total caso=" << dt << "s\n";

        resumen << caso.nombre << "," << n_sem << "," << popsize << "," << ngen << ","
                << agregado.size() << ","
                << std::setprecision(4) << hv_s << "," << hv_n << ","
                << std::setprecision(2) << c_sn << "," << c_ns << "," << dt << "\n";
    }
    std::cout << "\nResultados en: resultados/\n";
    return 0;
}
