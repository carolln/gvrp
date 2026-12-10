#include "vns.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <utility>
#include <vector>



constexpr double PENALTY_WEIGHT = 1000.0;
constexpr double UNSERVED_PENALTY = 1e6;
constexpr double EPSILON = 1e-9;

Evaluation evaluate_func(const Instance &inst, const Solution &sol) {
  Evaluation result;

  bool route_structure_valid = true;

  std::vector<int> visit_count(inst.nodes.size(), 0);

  for (const std::deque<int> &route : sol.routes) {
    if (route.empty())
      continue;

    double distance = 0.0;
    double remaining_fuel = inst.full_tank_capacity;
    int previous = 0;

    for (int node_id : route) {
      if (node_id < 0 || node_id >= static_cast<int>(inst.nodes.size())) {
        route_structure_valid = false;
        result.fuel_penalty += inst.full_tank_capacity;
        continue;
      }

      const node &current = inst.nodes.at(node_id);
      double segment =
          calculateEuclideanDistance(inst.nodes.at(previous), current);
      distance += segment;

      remaining_fuel -= segment;
      if (remaining_fuel < -EPSILON)
        result.fuel_penalty += -remaining_fuel;

      if (current.is_afs_recharging_station)
        remaining_fuel = inst.full_tank_capacity;

      if (!current.is_afs_recharging_station)
        visit_count.at(node_id)++;

      previous = node_id;
    }

    double return_segment =
        calculateEuclideanDistance(inst.nodes.at(previous), inst.nodes.at(0));
    distance += return_segment;

    remaining_fuel -= return_segment;
    if (remaining_fuel < -EPSILON)
      result.fuel_penalty += -remaining_fuel;

    result.total_distance += distance;


    if (distance > inst.max_distance + EPSILON) {
      route_structure_valid = false;
      result.distance_penalty += distance - inst.max_distance;
    }
  }


  for (int node_id : sol.unserved) {
    if (node_id > 0 && node_id < static_cast<int>(inst.nodes.size()))
      visit_count.at(node_id)++;
  }

  bool complete = sol.unserved.empty();
  for (int node_id = 1; node_id < inst.n; ++node_id) {
    if (!inst.nodes.at(node_id).is_afs_recharging_station &&
        visit_count.at(node_id) != 1) {
      complete = false;
    }
  }

  for (int node_id : sol.unserved) {
    if (node_id <= 0 || node_id >= static_cast<int>(inst.nodes.size()) ||
        inst.nodes.at(node_id).is_afs_recharging_station) {
      complete = false;
    }
  }

  if (!sol.routes.empty()) {
    for (const std::deque<int> &route : sol.routes)
      if (route.empty())
        complete = false;
  }


  result.score =
      result.total_distance +
      PENALTY_WEIGHT * (result.distance_penalty + result.fuel_penalty) +
      UNSERVED_PENALTY * sol.unserved.size();


  result.feasible =
      route_structure_valid && complete && result.fuel_penalty <= EPSILON;

  return result;
}

Solution generate_solution(const Instance &inst) {
  Solver s;
  Solution sol = s.solve(inst);
  return sol;
}


RouteCost route_cost(const Instance &inst, const std::deque<int> &route) {
  RouteCost cost;

  if (route.empty())
    return cost;

  double distance = 0.0;
  double remaining_fuel = inst.full_tank_capacity;
  double fuel_penalty = 0.0;
  int previous = 0;

  for (int node_id : route) {
    if (node_id < 0 || node_id >= (int)inst.nodes.size())
      continue;

    const node &current = inst.nodes.at(node_id);
    double segment =
        calculateEuclideanDistance(inst.nodes.at(previous), current);
    distance += segment;


    remaining_fuel -= segment;
    if (remaining_fuel < -EPSILON)
      fuel_penalty += -remaining_fuel;


    if (current.is_afs_recharging_station)
      remaining_fuel = inst.full_tank_capacity;

    previous = node_id;
  }

  double return_segment =
      calculateEuclideanDistance(inst.nodes.at(previous), inst.nodes.at(0));
  distance += return_segment;

  remaining_fuel -= return_segment;
  if (remaining_fuel < -EPSILON)
    fuel_penalty += -remaining_fuel;

  double distance_penalty = 0.0;
  if (distance > inst.max_distance + EPSILON)
    distance_penalty = distance - inst.max_distance;


  cost.distance = distance;
  cost.penalised =
      distance + PENALTY_WEIGHT * (distance_penalty + fuel_penalty);
  return cost;
}


static void remove_empty_routes(Solution &sol) {
  sol.routes.erase(std::remove_if(sol.routes.begin(), sol.routes.end(),
                                  [](const std::deque<int> &route) {
                                    return route.empty();
                                  }),
                   sol.routes.end());
}


static const int NEIGHBOURHOOD_SIZE = 10;

static std::vector<std::vector<int>> prepare_neighbours(const Instance &inst) {
  const int total = (int)inst.nodes.size();
  std::vector<std::vector<int>> near(total);
  std::vector<std::pair<double, int>> ordering;

  for (int v = 0; v < total; v++) {
    ordering.clear();

    for (int u = 0; u < total; u++) {
      if (u == v)
        continue;

      ordering.push_back(
          {calculateEuclideanDistance(inst.nodes.at(v), inst.nodes.at(u)), u});
    }

    int keep = std::min<int>(NEIGHBOURHOOD_SIZE, ordering.size());
    std::sort(ordering.begin(), ordering.end());

    near[v].reserve(keep);
    for (int i = 0; i < keep; i++){
      near[v].push_back(ordering[i].second);
    }
  }

  return near;
}

static bool improve_unserved(const Instance &inst, Solution &sol) {
  bool inserted = false;

  for (int index = 0; index < (int)sol.unserved.size();) {
    int v = sol.unserved[index];

    std::vector<double> current_cost(sol.routes.size(), 0.0);
    for (int a = 0; a < (int)sol.routes.size(); a++)
      current_cost[a] = route_cost(inst, sol.routes[a]).penalised;

    double best_delta = std::numeric_limits<double>::infinity();
    int best_route = -1;
    int best_position = 0;

    for (int a = 0; a < (int)sol.routes.size(); a++)
      for (int p = 0; p <= (int)sol.routes[a].size(); p++) {
        std::deque<int> candidate = sol.routes[a];
        candidate.insert(candidate.begin() + p, v);

        double delta = route_cost(inst, candidate).penalised - current_cost[a];

        if (delta < best_delta - EPSILON) {
          best_delta = delta;
          best_route = a;
          best_position = p;
        }
      }

    std::deque<int> new_route(1, v);
    double new_route_delta = route_cost(inst, new_route).penalised;

    if (new_route_delta < best_delta - EPSILON) {
      best_delta = new_route_delta;
      best_route = -1;
    }

    if (best_delta >= UNSERVED_PENALTY - EPSILON) {
      index++;
      continue;
    }

    if (best_route < 0)
      sol.routes.push_back(new_route);
    else
      sol.routes[best_route].insert(
          sol.routes[best_route].begin() + best_position, v);

    sol.unserved.erase(sol.unserved.begin() + index);
    inserted = true;
  }

  return inserted;
}


static bool improve_relocate(const Instance &inst, Solution &sol,
                             const std::vector<std::vector<int>> &near) {
  std::vector<std::pair<int, int>> position(inst.nodes.size(), {-1, -1});

  for (int a = 0; a < (int)sol.routes.size(); a++)
    for (int i = 0; i < (int)sol.routes[a].size(); i++)
      position[sol.routes[a][i]] = {a, i};

  for (int a = 0; a < (int)sol.routes.size(); a++) {
    for (int i = 0; i < (int)sol.routes[a].size(); i++) {
      int v = sol.routes[a][i];
      if (v < 0 || v >= (int)inst.nodes.size())
        continue;

      std::deque<int> without_v = sol.routes[a];
      without_v.erase(without_v.begin() + i);

      double cost_a = route_cost(inst, sol.routes[a]).penalised;
      double cost_without_v = route_cost(inst, without_v).penalised;

      for (int u : near[v]) {
        if (u == v)
          continue;

        int b = position[u].first;
        int j = position[u].second;

        if (b < 0)
          continue;

        for (int offset = 0; offset <= 1; offset++) {
          if (b == a) {
            int target = j - (j > i ? 1 : 0) + offset;

            if (target < 0 || target > (int)without_v.size())
              continue;

            std::deque<int> candidate = without_v;
            candidate.insert(candidate.begin() + target, v);

            if (route_cost(inst, candidate).penalised < cost_a - EPSILON) {
              sol.routes[a] = candidate;
              remove_empty_routes(sol);
              return true;
            }
          } else {
            int target = j + offset;

            if (target > (int)sol.routes[b].size())
              continue;

            std::deque<int> candidate_b = sol.routes[b];
            candidate_b.insert(candidate_b.begin() + target, v);

            double cost_b = route_cost(inst, sol.routes[b]).penalised;
            double candidate_cost =
                cost_without_v + route_cost(inst, candidate_b).penalised;

            if (candidate_cost < cost_a + cost_b - EPSILON) {
              sol.routes[a] = without_v;
              sol.routes[b] = candidate_b;
              remove_empty_routes(sol);
              return true;
            }
          }
        }
      }
    }
  }

  return false;
}

static bool improve_swap(const Instance &inst, Solution &sol,
                         const std::vector<std::vector<int>> &near) {
  std::vector<std::pair<int, int>> position(inst.nodes.size(), {-1, -1});

  for (int a = 0; a < (int)sol.routes.size(); a++)
    for (int i = 0; i < (int)sol.routes[a].size(); i++)
      position[sol.routes[a][i]] = {a, i};

  for (int a = 0; a < (int)sol.routes.size(); a++) {
    for (int i = 0; i < (int)sol.routes[a].size(); i++) {
      int v = sol.routes[a][i];
      if (v < 0 || v >= (int)inst.nodes.size())
        continue;

      for (int u : near[v]) {
        if (u == v)
          continue;

        int b = position[u].first;
        int j = position[u].second;

        if (b < 0 || b == a)
          continue;

        std::deque<int> candidate_a = sol.routes[a];
        std::deque<int> candidate_b = sol.routes[b];
        candidate_a[i] = u;
        candidate_b[j] = v;

        double current = route_cost(inst, sol.routes[a]).penalised +
                         route_cost(inst, sol.routes[b]).penalised;
        double candidate = route_cost(inst, candidate_a).penalised +
                           route_cost(inst, candidate_b).penalised;

        if (candidate < current - EPSILON) {
          sol.routes[a] = candidate_a;
          sol.routes[b] = candidate_b;
          return true;
        }
      }
    }
  }

  return false;
}

static bool improve_insert_afs(const Instance &inst, Solution &sol) {
  for (int a = 0; a < (int)sol.routes.size(); a++) {
    double current = route_cost(inst, sol.routes[a]).penalised;

    for (int p = 0; p <= (int)sol.routes[a].size(); p++) {
      for (int f : inst.afs_estacoes_reabastecimento) {
        if ((p > 0 && sol.routes[a][p - 1] == f) ||
            (p < (int)sol.routes[a].size() && sol.routes[a][p] == f))
          continue;

        std::deque<int> candidate = sol.routes[a];
        candidate.insert(candidate.begin() + p, f);

        if (route_cost(inst, candidate).penalised < current - EPSILON) {
          sol.routes[a] = candidate;
          return true;
        }
      }
    }
  }

  return false;
}


static bool improve_drop_afs(const Instance &inst, Solution &sol) {
  for (int a = 0; a < (int)sol.routes.size(); a++) {
    double current = route_cost(inst, sol.routes[a]).penalised;

    for (int i = 0; i < (int)sol.routes[a].size(); i++) {
      int node_id = sol.routes[a][i];

      if (node_id < 0 || node_id >= (int)inst.nodes.size())
        continue;
      if (!inst.nodes.at(node_id).is_afs_recharging_station)
        continue;

      std::deque<int> candidate = sol.routes[a];
      candidate.erase(candidate.begin() + i);

      bool vizinha_igual = (i > 0 && sol.routes[a][i - 1] == node_id) ||
                           (i + 1 < (int)sol.routes[a].size() &&
                            sol.routes[a][i + 1] == node_id);

      if (vizinha_igual ||
          route_cost(inst, candidate).penalised < current - EPSILON) {
        sol.routes[a] = candidate;
        return true;
      }
    }
  }

  return false;
}

static bool improve_replace_afs(const Instance &inst, Solution &sol) {
  for (int a = 0; a < (int)sol.routes.size(); a++) {
    double current = route_cost(inst, sol.routes[a]).penalised;

    for (int i = 0; i < (int)sol.routes[a].size(); i++) {
      int old_id = sol.routes[a][i];

      if (old_id < 0 || old_id >= (int)inst.nodes.size())
        continue;
      if (!inst.nodes.at(old_id).is_afs_recharging_station)
        continue;

      for (int f : inst.afs_estacoes_reabastecimento) {
        if (f == old_id)
          continue;

        std::deque<int> candidate = sol.routes[a];
        candidate[i] = f;

        if (route_cost(inst, candidate).penalised < current - EPSILON) {
          sol.routes[a] = candidate;
          return true;
        }
      }
    }
  }

  return false;
}


static bool improve_shift_afs(const Instance &inst, Solution &sol) {
  for (int a = 0; a < (int)sol.routes.size(); a++) {
    double current = route_cost(inst, sol.routes[a]).penalised;

    for (int i = 0; i < (int)sol.routes[a].size(); i++) {
      int station = sol.routes[a][i];

      if (station < 0 || station >= (int)inst.nodes.size())
        continue;
      if (!inst.nodes.at(station).is_afs_recharging_station)
        continue;

      std::deque<int> without = sol.routes[a];
      without.erase(without.begin() + i);

      for (int t = 0; t <= (int)without.size(); t++) {
        // Mesmo cuidado do N3: nao deixa duas iguais em sequencia.
        if ((t > 0 && without[t - 1] == station) ||
            (t < (int)without.size() && without[t] == station))
          continue;

        std::deque<int> candidate = without;
        candidate.insert(candidate.begin() + t, station);

        if (route_cost(inst, candidate).penalised < current - EPSILON) {
          sol.routes[a] = candidate;
          return true;
        }
      }
    }
  }

  return false;
}

void local_search(const Instance &inst, Solution &sol) {
  std::vector<std::vector<int>> near = prepare_neighbours(inst);
  bool improved = true;

  while (improved) {
    improved = false;

    remove_empty_routes(sol);

    if (improve_unserved(inst, sol)) {
      improved = true;
      continue;
    }

    if (improve_relocate(inst, sol, near)) {
      improved = true;
      continue;
    }

    if (improve_swap(inst, sol, near)) {
      improved = true;
      continue;
    }

    if (improve_insert_afs(inst, sol)) {
      improved = true;
      continue;
    }

    if (improve_drop_afs(inst, sol)) {
      improved = true;
      continue;
    }

    if (improve_replace_afs(inst, sol)) {
      improved = true;
      continue;
    }

    if (improve_shift_afs(inst, sol)) {
      improved = true;
      continue;
    }
  }

  remove_empty_routes(sol);
}


static std::mt19937 *rng;


static int random_index(int n) {
  std::uniform_int_distribution<int> distribution(0, n - 1);
  return distribution(*rng);
}

static void shake_n7(Solution &sol) {
  std::vector<std::pair<int, int>> positions;

  for (int a = 0; a < (int)sol.routes.size(); a++)
    for (int i = 0; i < (int)sol.routes[a].size(); i++)
      positions.push_back({a, i});

  if (positions.size() < 2)
    return;

  int first = random_index(positions.size());
  int second = random_index(positions.size());

  if (first == second)
    return;

  int a = positions[first].first;
  int i = positions[first].second;
  int b = positions[second].first;
  int j = positions[second].second;
  int v = sol.routes[a][i];

  if (a == b) {
    sol.routes[a].erase(sol.routes[a].begin() + i);

    if (j > i)
      j--;

    sol.routes[a].insert(sol.routes[a].begin() + j, v);
    return;
  }

  sol.routes[a].erase(sol.routes[a].begin() + i);
  sol.routes[b].insert(sol.routes[b].begin() + j, v);
}

static void shake_n8(Solution &sol) {
  if (sol.routes.size() < 2)
    return;

  int a = random_index(sol.routes.size());
  int b = random_index(sol.routes.size());

  if (a == b || sol.routes[a].empty() || sol.routes[b].empty())
    return;

  std::deque<int> &route_a = sol.routes[a];
  std::deque<int> &route_b = sol.routes[b];

  int i = random_index(route_a.size()) + 1;
  int j = random_index(route_b.size());

  while (i < (int)route_a.size() && j < (int)route_b.size()) {
    std::swap(route_a[i], route_b[j]);
    i++;
    j++;
  }
}

static void shake_n9(const Instance &inst, Solution &sol) {
  if (sol.routes.size() < 2)
    return;

  int a = random_index(sol.routes.size());
  int b = random_index(sol.routes.size());

  if (a == b || sol.routes[a].empty() || sol.routes[b].empty())
    return;

  const std::deque<int> &route_a = sol.routes[a];
  const std::deque<int> &route_b = sol.routes[b];

  int cut_a = 0;
  int cut_b = 0;
  double closest = std::numeric_limits<double>::infinity();

  for (int i = 0; i < (int)route_a.size(); i++)
    for (int j = 0; j < (int)route_b.size(); j++) {
      double distance = calculateEuclideanDistance(inst.nodes.at(route_a[i]), inst.nodes.at(route_b[j]));

      if (distance < closest) {
        closest = distance;
        cut_a = i;
        cut_b = j;
      }
    }

  std::deque<int> new_a(route_a.begin(), route_a.begin() + cut_a);
  new_a.insert(new_a.end(), route_b.begin() + cut_b, route_b.end());

  std::deque<int> new_b(route_b.begin(), route_b.begin() + cut_b);
  new_b.insert(new_b.end(), route_a.begin() + cut_a, route_a.end());

  sol.routes[a] = new_a;
  sol.routes[b] = new_b;
}

Solution shake(const Instance &inst, const Solution &sol, int k) {
  std::uniform_real_distribution<double> distribution(0.0, 1.0);
  Solution candidate = sol;

  for (int step = 0; step < k; step++) {
    double draw = distribution(*rng);

    if (draw < 0.5)
      shake_n7(candidate);
    else if (draw < 0.5 + 1.0 / 3.0)
      shake_n8(candidate);
    else
      shake_n9(inst, candidate);
  }

  return candidate;
}

Solution vns(const Instance &inst, int max_iterations, int k_max) {
  // std::random_device sd;
  rng = new std::mt19937(67);

  Solution current = generate_solution(inst);
  Solution best = current;
  Evaluation current_eval = evaluate_func(inst, current);
  Evaluation best_eval = current_eval;

  Solution best_feasible;
  Evaluation best_feasible_eval;
  bool has_feasible = false;

  if (current_eval.feasible) {
    best_feasible = current;
    best_feasible_eval = current_eval;
    has_feasible = true;
  }

  for (int i = 0; i < max_iterations; i++) {
    int k = 1;

    while (k <= k_max) {
      Solution candidate = shake(inst, current, k);
      local_search(inst, candidate);

      Evaluation candidate_eval = evaluate_func(inst, candidate);

      if (candidate_eval.feasible &&
          (!has_feasible ||
           candidate_eval.score < best_feasible_eval.score - EPSILON)) {
        best_feasible = candidate;
        best_feasible_eval = candidate_eval;
        has_feasible = true;
      }

      if (candidate_eval.score < current_eval.score - EPSILON) {
        current = std::move(candidate);
        current_eval = candidate_eval;
        if (current_eval.score < best_eval.score - EPSILON) {
          best = current;
          best_eval = current_eval;
        }
        k = 1;
      } else {
        k++;
      }
    }
  }

  delete rng;

  if (has_feasible) {
    return best_feasible;
  }
  return best;
}
