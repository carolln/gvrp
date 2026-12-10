/**
    Como usar: ./vns [numero de iterações] [k maximo] < [arquivo da instancia]
*/

#include "common/mcws_interface.hpp"
#include "common/structures.hpp"
#include "vns.hpp"
#include <bits/stdc++.h>
#include <string>

using namespace std;

Instance read_instance() {
  Instance inst;

  string line;
  auto read_parameter = [&]() {
    while (line.find('/') == string::npos && getline(cin, line)) {
    }
    double valor = stod(line.substr(line.find('/') + 1));
    line.clear();
    return valor;
  };

  string id2;
  char type;
  int id;
  double lon, lat;
  double num_vehicles;

  while (getline(cin, line)) {
    stringstream ss(line);
    if (!(ss >> id2 >> type >> lon >> lat)) {
      if (inst.nodes.empty())
        continue;
      break;
    }
    int id = inst.nodes.size();
    inst.nodes.push_back(node(id, id2, lon, lat, 0, type == 'f'));
    if (type == 'f')
      inst.afs_estacoes_reabastecimento.push_back(id);
  }

  inst.n = inst.nodes.size();

  inst.Q = read_parameter();
  inst.r = read_parameter();
  inst.TL = read_parameter();
  inst.v = read_parameter();
  inst.num_vehicles = read_parameter();
  inst.full_tank_capacity = inst.Q / inst.r;
  inst.max_distance = inst.TL * inst.v;
  return inst;
}

void print_solution(const Instance &inst, const Solution &sol, std::chrono::steady_clock::time_point begin) {
  int carro = 0;
  Evaluation eval = evaluate_func(inst, sol);
  std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();

  cout << "factivel=" << (eval.feasible ? "sim" : "nao")
       << " | score=" << eval.score << " | distancia=" << eval.total_distance
       << " | p2(combustivel)=" << eval.fuel_penalty
       << " | p3(distancia)=" << eval.distance_penalty
       << " | rotas=" << sol.routes.size()
       << " | clientes sem rota=" << sol.unserved.size()
       << " | tempo total=" << std::chrono::duration_cast<std::chrono::milliseconds> (end - begin).count() << "\n";

  for (int i = 0; i < (int)sol.routes.size(); i++) {
    carro++;
    cout << "carro " << carro << ":";

    for (int v : sol.routes.at(i))
      cout << " " << inst.nodes.at(v).id2;

    cout << " (" << route_cost(inst, sol.routes.at(i)).distance << " miles)\n";
  }

  if (!sol.unserved.empty()) {
    cout << "sem rota:";

    for (int v : sol.unserved)
      cout << " " << inst.nodes.at(v).id2;

    cout << "\n";
  }
}

signed main(int argc, char **argv) {

  std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();
  Instance instance = read_instance();

  int numero_iteracoes = 50;
  int kmax = 9;
  if (argc > 1) {
    numero_iteracoes = stoi(argv[1]);
    if (argc > 2) {
      kmax = stoi(argv[2]);
    }
  } else {
    cout << "Usando parametros padrão\nComo usar: ./vns [numero de iterações] "
            "[k maximo] < [arquivo da instancia]\n";
  }
  print_solution(instance, vns(instance, numero_iteracoes, kmax), begin);

  return 0;
}