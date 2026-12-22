#include <iostream>
#include <Windows.h>
#include <string>
#include <fstream>
#include <unordered_map>

#include "Pipe.h"
#include "CS.h"
#include "Network.h"
#include "utils.h"

using namespace std;

// show function

void show_all(const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations)
{
    show_all_pipes(pipes);
    show_all_stations(stations);
}

// file

void save_data(const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations, const Network& network)
{
    string name_file;
    name_file = string_input("Enter the name of the file where the data should be saved: ");
    ofstream file(name_file);
    if (!file)
    {
        cout << "Cannot open file " << name_file << " for save data.\n";
        return;
    }

    save_pipes(file, pipes);
    save_stations(file, stations);
    save_network(file, network);

    file.close();
    if (file.fail())
    {
        cout << "Error while writing to file " << name_file << ". The data may be incomplete.\n";
        return;
    }
    cout << "The data was saved in file " << name_file << "\n";
}

void load_data(unordered_map<int, Pipe>& pipes, unordered_map<int, CS>& stations, Network& network)
{
    string name_file;
    name_file = string_input("Enter the name of the file from which to load the data: ");
    ifstream file(name_file);
    if (!file)
    {
        cout << "File " << name_file << " not found!\n";
        return;
    }

    unordered_map<int, Pipe> loaded_pipes;
    unordered_map<int, CS> loaded_stations;
    Network loaded_network;

    if (!load_pipes(file, loaded_pipes) || !load_stations(file, loaded_stations) ||
        !load_network(file, loaded_pipes, loaded_stations, loaded_network))
    {
        cout << "File " << name_file << " is corrupted. The data was not loaded.\n";
        return;
    }

    file.close();
    pipes = loaded_pipes;
    stations = loaded_stations;
    network = loaded_network;
    cout << "Data loaded from " << name_file << "\n";
}

// menu

void menu()
{
    cout << "\n\n 1. Add pipe\n";
    cout << " 2. Add cs\n";
    cout << " 3. View all objects\n";
    cout << " 4. Search pipes\n";
    cout << " 5. Search compressor stations\n";
    cout << " 6. Edit / delete pipes\n";
    cout << " 7. Edit / delete compressor stations\n";
    cout << " 8. Save data to a file\n";
    cout << " 9. Load data from a file\n";
    cout << " 10. Connect compressor stations\n";
    cout << " 11. Topological sort\n";
    cout << " 12. Show network\n";
    cout << " 13. Maximum flow\n";
    cout << " 14. Shortest path\n";
    cout << " 0. Exit\n";
}

int main()
{
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);

    unordered_map<int, Pipe> pipes;
    unordered_map<int, CS> stations;
    Network network;

    int option;
    while (true)
    {
        menu();
        option = int_input("\nSelect one of the menu items: ", 0, 14);

        if (option == 1) add_pipe(pipes);
        else if (option == 2) add_cs(stations);
        else if (option == 3) show_all(pipes, stations);
        else if (option == 4) find_pipes(pipes);
        else if (option == 5) find_stations(stations);
        else if (option == 6)
        {
            edit_pipes(pipes);
            remove_invalid_connections(network, pipes, stations);
        }
        else if (option == 7)
        {
            edit_stations(stations);
            remove_invalid_connections(network, pipes, stations);
        }
        else if (option == 8) save_data(pipes, stations, network);
        else if (option == 9) load_data(pipes, stations, network);
        else if (option == 10) connect_stations(pipes, stations, network);
        else if (option == 11) show_topological_order(stations, network);
        else if (option == 12) show_network(network, pipes);
        else if (option == 13) show_max_flow(pipes, stations, network);
        else if (option == 14) show_shortest_path(pipes, stations, network);
        else if (option == 0) break;
    }
    return 0;
}
