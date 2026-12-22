#include <iostream>
#include <algorithm>
#include <cmath>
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

// network calculations

static bool input_route(const unordered_map<int, CS>& stations, int& source, int& destination)
{
    if (stations.size() < 2)
    {
        cout << "Add at least two compressor stations first.\n";
        return false;
    }

    show_all_stations(stations);
    int max_station_id = sorted_keys(stations).back();
    source = int_input("Source station ID: ", 1, max_station_id);
    destination = int_input("Destination station ID: ", 1, max_station_id);
    if (source == destination || stations.count(source) == 0 || stations.count(destination) == 0)
    {
        cout << "Choose two different existing stations.\n";
        return false;
    }
    return true;
}

struct ResidualEdge
{
    int to;
    size_t reverse_index;
    double capacity;
};

static double max_flow(const unordered_map<int, Pipe>& pipes, const Network& network,
                       int source, int destination)
{
    unordered_map<int, vector<size_t>> adjacent;
    vector<ResidualEdge> edges;
    for (int id : sorted_keys(network))
    {
        const Connection& connection = network.at(id);
        double capacity = pipes.at(id).capacity();
        if (capacity <= 0)
            continue;

        size_t forward = edges.size();
        adjacent[connection.get_from()].push_back(forward);
        adjacent[connection.get_to()].push_back(forward + 1);
        edges.push_back({connection.get_to(), forward + 1, capacity});
        edges.push_back({connection.get_from(), forward, 0});
    }

    double total = 0;
    while (true)
    {
        // Find an augmenting path by breadth-first search.
        unordered_map<int, size_t> previous;
        vector<int> pending = {source};
        for (size_t i = 0; i < pending.size() && previous.count(destination) == 0; ++i)
        {
            for (size_t index : adjacent[pending[i]])
            {
                const ResidualEdge& edge = edges[index];
                if (edge.capacity > 0 && edge.to != source && previous.emplace(edge.to, index).second)
                    pending.push_back(edge.to);
            }
        }
        if (previous.count(destination) == 0)
            return total;

        double amount = edges[previous.at(destination)].capacity;
        for (int id = destination; id != source;)
        {
            const ResidualEdge& edge = edges[previous.at(id)];
            amount = min(amount, edge.capacity);
            id = edges[edge.reverse_index].to;
        }
        for (int id = destination; id != source;)
        {
            ResidualEdge& edge = edges[previous.at(id)];
            ResidualEdge& reverse = edges[edge.reverse_index];
            edge.capacity -= amount;
            reverse.capacity += amount;
            id = reverse.to;
        }
        total += amount;
    }
}

void show_max_flow(const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations, const Network& network)
{
    int source, destination;
    if (input_route(stations, source, destination))
    {
        double total = max_flow(pipes, network, source, destination);
        cout << "Maximum flow: " << total << " (model units)\n";
    }
}

void show_shortest_path(const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations, const Network& network)
{
    int source, destination;
    if (!input_route(stations, source, destination))
        return;

    vector<int> station_ids = sorted_keys(stations);
    vector<int> pipe_ids = sorted_keys(network);
    unordered_map<int, double> distance;
    unordered_map<int, int> previous_pipe;
    unordered_set<int> processed;
    distance.emplace(source, 0);

    // Dijkstra's algorithm: process the closest reachable station first.
    while (true)
    {
        int current = 0;
        double best = INFINITY;
        for (int id : station_ids)
        {
            auto known = distance.find(id);
            if (processed.count(id) == 0 && known != distance.end() && known->second < best)
            {
                current = id;
                best = known->second;
            }
        }
        if (current == 0)
        {
            cout << "No route between the selected stations.\n";
            return;
        }
        if (current == destination)
            break;
        processed.insert(current);

        for (int pipe_id : pipe_ids)
        {
            const Connection& connection = network.at(pipe_id);
            int to = connection.get_to();
            if (connection.get_from() != current || processed.count(to) != 0)
                continue;

            double candidate = best + pipes.at(pipe_id).path_weight();
            auto known = distance.find(to);
            if (isfinite(candidate) && (known == distance.end() || candidate < known->second))
            {
                distance[to] = candidate;
                previous_pipe[to] = pipe_id;
            }
        }
    }

    vector<int> path;
    for (int id = destination; id != source;)
    {
        int pipe_id = previous_pipe.at(id);
        path.push_back(pipe_id);
        id = network.at(pipe_id).get_from();
    }
    reverse(path.begin(), path.end());

    cout << "Shortest path (station IDs): " << source;
    for (int pipe_id : path)
        cout << " -> " << network.at(pipe_id).get_to();
    cout << "\nPipe IDs:";
    for (int pipe_id : path)
        cout << " " << pipe_id;
    cout << "\nTotal length: " << distance.at(destination) << " km\n";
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
