#pragma once
#include <vector>
#include "structures.hpp"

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