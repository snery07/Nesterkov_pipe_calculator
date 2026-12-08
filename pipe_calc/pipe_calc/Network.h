#pragma once

#include "Pipe.h"
#include "CS.h"

struct Connection
{
    int from;
    int to;
};

using Network = unordered_map<int, Connection>;

void connect_stations(unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations, Network& network);
void show_network(const Network& network, const unordered_map<int, Pipe>& pipes);
void show_topological_order(const unordered_map<int, CS>& stations, const Network& network);
void remove_invalid_connections(Network& network, const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations);
bool load_network(ifstream& file, const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations, Network& network);
void save_network(ofstream& file, const Network& network);
