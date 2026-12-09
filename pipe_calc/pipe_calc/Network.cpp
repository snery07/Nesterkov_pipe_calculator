#include <iostream>
#include <string>
#include <vector>
#include <unordered_set>

#include "Network.h"
#include "utils.h"

using namespace std;

Connection::Connection(int from, int to) : from(from), to(to)
{
}

// getters

int Connection::get_from() const
{
    return from;
}

int Connection::get_to() const
{
    return to;
}

// show and file

void Connection::show(const Pipe& pipe) const
{
    cout << "Station " << from << " -> " << to << " | pipe " << pipe.get_id()
         << " (" << pipe.get_diameter() << " mm)\n";
}

void Connection::save(ofstream& file, int pipe_id) const
{
    file << pipe_id << " " << from << " " << to << "\n";
}

bool Connection::load(ifstream& file)
{
    return (file >> from >> to) && from != to;
}

// addition function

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

// editing function

void remove_invalid_connections(Network& network, const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations)
{
    for (auto it = network.begin(); it != network.end();)
    {
        const Connection& edge = it->second;
        if (pipes.count(it->first) == 0 || stations.count(edge.get_from()) == 0 || stations.count(edge.get_to()) == 0)
            it = network.erase(it);
        else
            ++it;
    }
}

// show functions

void show_network(const Network& network, const unordered_map<int, Pipe>& pipes)
{
    if (network.empty())
    {
        cout << "No connections yet.\n";
        return;
    }
    for (int id : sorted_keys(network))
        network.at(id).show(pipes.at(id));
}

void show_topological_order(const unordered_map<int, CS>& stations, const Network& network)
{
    if (stations.empty())
    {
        cout << "No compressor stations yet.\n";
        return;
    }

    vector<int> station_ids = sorted_keys(stations);
    vector<int> order;
    unordered_set<int> processed;
    while (order.size() < station_ids.size())
    {
        int next_station = 0;
        for (int id : station_ids)
        {
            if (processed.count(id) != 0)
                continue;

            bool can_add = true;
            for (const auto& item : network)
            {
                const Connection& edge = item.second;
                if (edge.get_to() == id && processed.count(edge.get_from()) == 0)
                {
                    can_add = false;
                    break;
                }
            }
            if (can_add)
            {
                next_station = id;
                break;
            }
        }

        if (next_station == 0)
        {
            cout << "Topological sorting is impossible: the network contains a cycle.\n";
            return;
        }
        order.push_back(next_station);
        processed.insert(next_station);
    }
    cout << "Topological order (station IDs):";
    for (int id : order)
        cout << " " << id;
    cout << "\n";
}

// file

void save_network(ofstream& file, const Network& network)
{
    file << "NETWORK " << network.size() << "\n";
    for (int id : sorted_keys(network))
        network.at(id).save(file, id);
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
        if (!(file >> pipe_id) || !edge.load(file))
            return false;
        auto pipe = pipes.find(pipe_id);
        if (pipe == pipes.end() || !valid_pipe_diameter(pipe->second.get_diameter()) ||
            stations.count(edge.get_from()) == 0 || stations.count(edge.get_to()) == 0 ||
            !network.emplace(pipe_id, edge).second)
            return false;
    }
    file >> ws;
    return file.eof() && !file.bad();
}
