#include <iostream>
#include <set>

#include "Network.h"
#include "utils.h"

void connect_stations(unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations, Network& network)
{
    if (stations.size() < 2)
    {
        cout << "Add at least two compressor stations first.\n";
        return;
    }

    show_all_stations(stations);
    int max_station_id = 0;
    for (const auto& station : stations)
        if (station.first > max_station_id)
            max_station_id = station.first;

    int from = int_input("Inlet station ID: ", 1, max_station_id);
    int to = int_input("Outlet station ID: ", 1, max_station_id);
    if (from == to || stations.count(from) == 0 || stations.count(to) == 0)
    {
        cout << "Choose two different existing stations.\n";
        return;
    }

    int diameter = input_pipe_diameter();
    int pipe_id = 0;
    for (int id : sorted_keys(pipes))
    {
        if (network.count(id) == 0 && pipes.at(id).get_diameter() == diameter)
        {
            pipe_id = id;
            break;
        }
    }
    if (pipe_id == 0)
    {
        cout << "No free pipe of this diameter. Create a new pipe.\n";
        pipe_id = add_pipe(pipes, diameter);
    }

    network.emplace(pipe_id, Connection{from, to});
    cout << "Connected station " << from << " -> " << to << " via pipe " << pipe_id << ".\n";
}

void show_network(const Network& network, const unordered_map<int, Pipe>& pipes)
{
    if (network.empty())
        cout << "No connections yet.\n";
    for (int id : sorted_keys(network))
    {
        const Connection& edge = network.at(id);
        cout << "Station " << edge.from << " -> " << edge.to << " | pipe " << id
             << " (" << pipes.at(id).get_diameter() << " mm)\n";
    }
}

void show_topological_order(const unordered_map<int, CS>& stations, const Network& network)
{
    if (stations.empty())
    {
        cout << "No compressor stations yet.\n";
        return;
    }

    unordered_map<int, size_t> incoming;
    unordered_map<int, vector<int>> outgoing;
    for (const auto& station : stations)
        incoming.emplace(station.first, 0);
    for (const auto& item : network)
    {
        const Connection& edge = item.second;
        outgoing[edge.from].push_back(edge.to);
        ++incoming.at(edge.to);
    }

    set<int> ready;
    for (const auto& entry : incoming)
        if (entry.second == 0)
            ready.insert(entry.first);

    vector<int> order;
    while (!ready.empty())
    {
        int id = *ready.begin();
        ready.erase(ready.begin());
        order.push_back(id);
        auto edges = outgoing.find(id);
        if (edges != outgoing.end())
            for (int to : edges->second)
                if (--incoming.at(to) == 0)
                    ready.insert(to);
    }

    if (order.size() != stations.size())
    {
        cout << "Topological sorting is impossible: the network contains a cycle.\n";
        return;
    }
    cout << "Topological order (station IDs):";
    for (int id : order)
        cout << " " << id;
    cout << "\n";
}

void remove_invalid_connections(Network& network, const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations)
{
    for (auto it = network.begin(); it != network.end();)
    {
        const Connection& edge = it->second;
        if (pipes.count(it->first) == 0 || stations.count(edge.from) == 0 || stations.count(edge.to) == 0)
            it = network.erase(it);
        else
            ++it;
    }
}

bool load_network(ifstream& file, const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations, Network& network)
{
    file >> ws;
    if (file.eof())
        return !file.bad();

    string section;
    size_t count;
    if (!(file >> section >> count) || section != "NETWORK" || count > pipes.size())
        return false;

    for (size_t i = 0; i < count; ++i)
    {
        int pipe_id;
        Connection edge;
        if (!(file >> pipe_id >> edge.from >> edge.to))
            return false;
        auto pipe = pipes.find(pipe_id);
        if (pipe == pipes.end() || !valid_pipe_diameter(pipe->second.get_diameter()) ||
            edge.from == edge.to || stations.count(edge.from) == 0 || stations.count(edge.to) == 0 ||
            !network.emplace(pipe_id, edge).second)
            return false;
    }
    file >> ws;
    return file.eof() && !file.bad();
}

void save_network(ofstream& file, const Network& network)
{
    file << "NETWORK " << network.size() << "\n";
    for (int id : sorted_keys(network))
    {
        const Connection& edge = network.at(id);
        file << id << " " << edge.from << " " << edge.to << "\n";
    }
}
