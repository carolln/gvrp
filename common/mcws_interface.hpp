#pragma once
#include <vector>
#include "structures.hpp"

double calculateEuclideanDistance(node node1, node node2);

struct Solution {
  vector<deque<int>> routes;
  vector<int> unserved;
  double total_distance;
  bool complete;
  vector<tour> all_tours;
};


class Solver{
public:
    Solution solve(const Instance &inst);
};