#pragma once

#include <fstream>
#include <unordered_map>

#include "Pipe.h"
#include "CS.h"

using namespace std;

class Connection
{
private:
    int from;
    int to;

public:
    Connection(int from = 0, int to = 0);

    // getters
    int get_from() const;
    int get_to() const;

    // show and file
    void show(const Pipe& pipe) const;
    void save(ofstream& file, int pipe_id) const;
    bool load(ifstream& file);
};

using Network = unordered_map<int, Connection>;

// addition and editing functions
void connect_stations(unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations, Network& network);
void remove_invalid_connections(Network& network, const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations);

// show functions
void show_network(const Network& network, const unordered_map<int, Pipe>& pipes);
void show_topological_order(const unordered_map<int, CS>& stations, const Network& network);

// network calculations
void show_max_flow(const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations, const Network& network);
void show_shortest_path(const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations, const Network& network);

// file
void save_network(ofstream& file, const Network& network);
bool load_network(ifstream& file, const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations, Network& network);
