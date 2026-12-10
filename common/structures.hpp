#pragma once

#include <string>
#include <vector>
#include <deque>
using namespace std;

struct node
{

  int id;
  string id2;
  double x, y;
  int demand; // PARA AFSs, DEMAND EH
  bool is_afs_recharging_station;

  node(int idd, string idd2, double xcord, double ycord, int demandd,
       bool is_afs = false)
  {
    id2 = idd2;
    id = idd;
    x = xcord;
    y = ycord;
    demand = demandd;
    is_afs_recharging_station = is_afs;
  }
};

struct tour
{
  double distance;
  double fuel;
  deque<int> lista;
  bool feasible = true;
  bool has_afs = false;

  double distance_rightmost_afs;
  double distance_leftmost_afs;

  tour()
  {
    distance = 0;
    // incluso.assign(n, 0);
  }

  void concat_lists(tour t2)
  {
    lista.insert(lista.end(), t2.lista.begin(), t2.lista.end());
  }
};

struct Instance{
  vector<node> nodes;
  vector<int> afs_estacoes_reabastecimento;
  double Q; 
  double r;
  double TL;
  double v;
  double num_vehicles;
  double full_tank_capacity;
  double max_distance;
  int n;
};

