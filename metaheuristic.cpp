#include <bits/stdc++.h>
#include "common/mcws_interface.hpp"
#include "common/structures.hpp"
#include "vns.hpp"

using namespace std;

Solution generate_solution(const Instance& inst){
    Solver s;
    return s.solve(inst);
}

Instance read_instance(){
    Instance inst;
    
    string line;
    auto read_parameter = [&]()
    {
        while (line.find('/') == string::npos && getline(cin, line))
        {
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

    while (getline(cin, line))
    {
        stringstream ss(line);
        if (!(ss >> id2 >> type >> lon >> lat))
        {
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




signed main (int argc, char** argv){
    Instance instance = read_instance();

    

    Solution inicial = generate_solution(instance);

    

    return 0;
}
