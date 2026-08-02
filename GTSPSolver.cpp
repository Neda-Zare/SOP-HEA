//
// Created by admin on 8/8/2025.
//

#include <string>
#include <vector>
#include <fstream>
#include "iostream"
#include "data.h"






void writeGTPFile(const std::string& filePath,
                  const std::vector<std::vector<int>>& distMatrix,
                  const std::vector<std::vector<int>>& localClusters) {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[ERROR] Cannot open " << filePath << " for writing\n";
        return;
    }

    file << "NAME: test\n";
    file << "TYPE: GTSP\n";
    file << "DIMENSION: " << distMatrix.size() << "\n";
    file << "GTSP_SETS: " << localClusters.size() << "\n";
    file << "EDGE_WEIGHT_TYPE: EXPLICIT\n";
    file << "EDGE_WEIGHT_FORMAT: FULL_MATRIX\n";
    file << "EDGE_WEIGHT_SECTION\n";

    for (const auto& row : distMatrix) {
        for (int val : row) file << val << " ";
        file << "\n";
    }

    file << "GTSP_SET_SECTION\n";
    for (int i = 0; i < localClusters.size(); ++i) {   // selected clusters
        file << i + 1 << " ";                          // 1-based index
        for (int v : localClusters[i]) file << (v + 1) << " ";
        file << -1 << "\n";
    }

    file << "EOF\n";
    file.close();
}

void writeParFile(const std::string& parFile,
                  const std::string& gtpFile,
                  const std::string& tourFile) {
    std::ofstream file(parFile);
    if (!file.is_open()) {
        std::cerr << "[ERROR] Cannot open " << parFile << " for writing\n";
        return;
    }

    file << "PROBLEM_FILE = " << gtpFile << "\n";
    file << "TOUR_FILE = " << tourFile << "\n";
    file << "RUNS = 1\n";
    file << "TRACE_LEVEL = 0\n";
    file.close();
}


std::vector<int> parseTour(const std::string& tourFile) {
    std::ifstream file(tourFile);
    std::vector<int> tour;

    if (!file.is_open()) {
        std::cerr << "[ERROR] Cannot open " << tourFile << " for reading.\n";
        return tour;
    }

    std::string line;
    bool readingTour = false;
    while (std::getline(file, line)) {
        if (line.find("TOUR_SECTION") != std::string::npos) {
            readingTour = true;
            continue;
        }
        if (readingTour) {
            if (line == "-1" || line == "EOF") break;
            int node = std::stoi(line);
            tour.push_back(node - 1);  // convert to 0-based index
        }
    }
    file.close();
    return tour;
}

Solution runGLKH(const std::vector<int> & selected_clusters) {
    const auto & vertices = getVertices();
    const auto& t = getTimes();
    const auto& clusters = getClusters();
    std::string base_path = "/mnt/c/Users/admin/CLionProjects/HEA/cmake-build-debug-wsl/";


    // create GLKH files and run
    std::string gtpFile = base_path + "/glkh_input.gtp";
    std::string parFile = base_path + "/glkh_config.par";
    std::string tourFile = base_path + "/glkh_output.tour";

    // create local mapping (vertexes)
    std::vector<int> idMapping;
    std::vector<std::vector<int>> localClusters;
    for (int cid : selected_clusters) {
        std::vector<int> newCluster;
        for (int v : clusters[cid].vertices) {
            idMapping.push_back(v);
            newCluster.push_back(idMapping.size() - 1);
        }
        localClusters.push_back(newCluster);
    }

    // local distance matrix
    int size = idMapping.size();
    std::vector<std::vector<int>> localDist(size, std::vector<int>(size));
    for (int i = 0; i < size; ++i)
        for (int j = 0; j < size; ++j)
            localDist[i][j] = t[idMapping[i]][idMapping[j]];




    writeGTPFile(gtpFile, localDist, localClusters);
    writeParFile(parFile, gtpFile, tourFile);

    std::string glkh_path = "/home/neda/GLKH-1.1/GLKH";
    std::string command = "cd /home/neda/GLKH-1.1 && " + glkh_path + " " + parFile;
    std::cout << "[INFO] Running GLKH: " << command << std::endl;

    int result = system(command.c_str());
    if (result != 0) {
        std::cerr << "[ERROR] GLKH execution failed with code: " << result << "\n";
    }

    std::vector<int> localTour = parseTour(tourFile);
    std::vector<Vertex> finalTour;
    for (int localVid : localTour) {
        finalTour.push_back(vertices[idMapping[localVid]]);
    }

    if (finalTour.back().id != 0) {
        finalTour.push_back(vertices[0]);
    }


    //create initial solution
    Solution sol;
    sol.tour = finalTour;
    sol.evaluate();

    return sol;

}



