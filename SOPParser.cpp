//
// Created by admin on 8/8/2025.
//

#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>
#include <string>
#include "data.h"
#include "GTSPSolver.h"



static double euclidean_distance_ceil(double x1, double y1, double x2, double y2) {
    return std::ceil(std::sqrt((x1 - x2)*(x1 - x2) + (y1 - y2)*(y1 - y2)));
}

void parseSOP(const std::string& filename) {
    std::ifstream in(filename);
    if (!in.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }

    std::string line;
    int dimension = 0;
    double Tmax = 0.0;
    int num_sets = 0;

    struct Coord { double x, y; };
    std::vector<Coord> coords;

    std::vector<Cluster> clusters;
    std::vector<Vertex> vertices;

    while (std::getline(in, line)) {
        if (line.rfind("DIMENSION", 0) == 0) {
            dimension = std::stoi(line.substr(line.find(":") + 1));
            coords.resize(dimension);
        }
        else if (line.rfind("TMAX", 0) == 0) {
            Tmax = std::stod(line.substr(line.find(":") + 1));
        }
        else if (line.rfind("SETS", 0) == 0) {
            num_sets = std::stoi(line.substr(line.find(":") + 1));
            clusters.resize(num_sets);
        }
        else if (line == "NODE_COORD_SECTION") {
            for (int i = 0; i < dimension; i++) {
                int id; double x, y;
                in >> id >> x >> y;
                coords[id - 1] = {x, y};
                vertices.push_back({id - 1, -1}); // convert to 0-based
            }
        }
        else if (line.rfind("GTSP_SET_SECTION", 0) == 0) {
            for (int i = 0; i < num_sets; i++) {
                int set_id;
                double profit;
                in >> set_id >> profit;
                clusters[set_id].id = set_id; // 0-based cluster ID
                clusters[set_id].profit = profit;

                std::string vertex_line;
                std::getline(in, vertex_line);
                std::stringstream ss(vertex_line);
                int vid;
                while (ss >> vid) {
                    vid -= 1; //  0-based
                    clusters[set_id].vertices.push_back(vid);
                    vertices[vid].cluster_id = set_id;
                }
            }
        }
    }
    in.close();

    // create distance matrix
    std::vector<std::vector<double>> times(dimension, std::vector<double>(dimension, 0.0));
    for (int i = 0; i < dimension; i++) {
        for (int j = 0; j < dimension; j++) {
            if (i != j) {
                times[i][j] = euclidean_distance_ceil(
                        coords[i].x, coords[i].y,
                        coords[j].x, coords[j].y
                );
            }
        }
    }


    setTimes(times);
    setClusters(clusters);
    setVertices(vertices);
    setTmax(Tmax);

    std::cout << "Parsed SOP instance: " << filename << "\n";
    std::cout << "DIMENSION = " << dimension << ", TMAX = " << Tmax
              << ", SETS = " << num_sets << "\n";
}
