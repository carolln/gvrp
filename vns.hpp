#pragma once
#include "common/mcws_interface.hpp"
#include "common/structures.hpp"

// Custo de UMA rota, devolvido por route_cost().
//   distance  : milhas percorridas (deposito -> ... -> deposito)
//   penalised : distance + PENALTY_WEIGHT*(excesso de max_distance + deficit
//   de tanque)
// Os movimentos da busca local comparam `penalised`; `distance` serve so' para
// impressao e conferencia.
struct RouteCost {
  double distance = 0.0;
  double penalised = 0.0;
};

// Resultado de evaluate_func() para uma solucao inteira.
//   total_distance : soma das distancias das rotas
//   fuel_penalty   : p2, milhas gastas alem do tanque
//   distance_penalty : p3, milhas que a rota passa de max_distance
//   score          : total_distance + 1000*(p2 + p3) + 1e6*|unserved|,
//                    onde p3 e' o excesso de max_distance por rota -- e' este
//                    campo que o laco do VNS compara
//   feasible       : so' informativo (o VNS nao le); segue o modelo do MCWS:
//                    p2 = 0, cobertura completa e nenhuma rota acima de
//                    max_distance. Tempo nao entra
struct Evaluation {
  double total_distance = 0.0;
  double fuel_penalty = 0.0;
  double distance_penalty = 0.0;
  double score = 0.0;

  bool feasible = false;
};

// Custo penalizado de uma rota isolada: distancia + 1000*(excesso de
// max_distance + deficit de combustivel). Mesmo modelo do MCWS, sem tempo.
// Os movimentos usam isso para julgar uma rota sem reconstruir a solucao
// inteira a cada candidato.
RouteCost route_cost(const Instance &inst, const std::deque<int> &route);

// Mede a solucao inteira: distancia, p2, p3, score e o booleano `feasible`.
Evaluation evaluate_func(const Instance &inst, const Solution &sol);

// Solucao inicial: MCWS do repositorio (Solver::solve).
Solution generate_solution(const Instance &inst);

// Perturbacao de N7..N9: empilha k movimentos aleatorios e devolve a copia
// perturbada. Nao avalia e nao cria/destroi no'.
Solution shake(const Instance &inst, const Solution &sol, int k);

// VND (N1..N6 + reinsercao de cliente sem rota) ate um minimo local.
// Muda `sol` no lugar e nunca deixa rota vazia.
void local_search(const Instance &inst, Solution &sol);

// Laco principal do VNS. `max_iterations` conta rodadas da escada
// k = 1..k_max; como k volta a 1 a cada melhoria, uma rodada pode chamar
// local_search() varias vezes.
// Retorna a melhor solucao FACTIVEL vista (feasible == true); se nenhuma
// apareceu, retorna a melhor pelo score, mesmo infactivel.
Solution vns(const Instance &inst, int max_iterations = 50, int k_max = 9);
