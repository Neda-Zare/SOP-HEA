//
// Created by admin on 8/11/2025.
//
#include <iostream>
#include <fstream>
#include <vector>
#include <cstdlib>// for system()
#include "data.h"



void writeTSPFile(const Solution& sol, const std::string& filename) {
    std::ofstream fout(filename);
    if (!fout.is_open()) {
        std::cerr << "[ERROR] Cannot open " << filename << " for writing\n";
        return;
    }

    fout << "NAME: problem\n";
    fout << "TYPE: TSP\n";
    fout << "DIMENSION: " << sol.tour.size() << "\n";
    fout << "EDGE_WEIGHT_TYPE: EXPLICIT\n";
    fout << "EDGE_WEIGHT_FORMAT: FULL_MATRIX\n";
    fout << "EDGE_WEIGHT_SECTION\n";

    const auto& times = getTimes();

    for (size_t i = 0; i < sol.tour.size(); ++i) {
        for (size_t j = 0; j < sol.tour.size(); ++j) {
            fout << times[sol.tour[i].id][sol.tour[j].id] << " ";
        }
        fout << "\n";
    }


    fout << "EOF\n";
}


void writePARFile(const std::string& par_filename, const std::string& tsp_filename, const std::string& out_filename) {
    std::ofstream fout(par_filename);
    if (!fout.is_open()) {
        std::cerr << "[ERROR] Cannot open " << par_filename << " for writing\n";
        return;
    }
    fout << "PROBLEM_FILE = " << tsp_filename << "\n";
    fout << "OUTPUT_TOUR_FILE = " << out_filename << "\n";
    fout << "RUNS = 1\n";
    fout << "TRACE_LEVEL = 0\n";
    fout << "MAX_TRIALS = 1000\n";
    fout << "MAX_SWAPS = 1000\n";
    fout << "KICKS = 3\n";
    fout << "KICK_TYPE = 4\n";
    fout << "INITIAL_TOUR_ALGORITHM = WALK\n";;
}

Solution runLKH(const Solution& sol) {

    std::string tsp_filename = "temp.tsp";
    std::string par_filename = "temp.par";
    std::string out_filename = "temp.tour";

    writeTSPFile(sol, tsp_filename);
    writePARFile(par_filename, tsp_filename, out_filename);

    // LKH running

    std::string cmd = "/home/neda/LKH-2.0.11/LKH " + par_filename + " > /dev/null";
    int ret = std::system(cmd.c_str());
    if (ret != 0) {
        std::cerr << "[ERROR] LKH execution failed\n";
        return sol;
    }

    // read output of LKH
    Solution new_sol = sol;
    std::ifstream fin(out_filename);
    if (!fin.is_open()) {
        std::cerr << "[ERROR] Cannot open output tour file\n";
        return sol;
    }
    // go to TOUR_SECTION
    std::string line;
    while (std::getline(fin, line)) {
        if (line == "TOUR_SECTION") break;
    }

    std::vector<Vertex> new_tour;
    int v;
    while (fin >> v) {
        if (v == -1) break; // -1 : end of the tour in LKH format
        if (v >= 1 && v <= (int)sol.tour.size()) {

            //convert LKH(1-based) to local vertex
            new_tour.push_back(sol.tour[v - 1]);
        }
    }

    new_sol.tour = new_tour;
    new_sol.evaluate();

    return new_sol;
}

