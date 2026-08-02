//
// Created by admin on 7/23/2025.
//

#ifndef HEA_DATA_H
#define HEA_DATA_H

#include <vector>
#include <unordered_set>

struct Solution;

struct BestInsertion {
    int vertex;
    int position;
    double extra_cost;

};

struct Vertex {
    int id;
    int cluster_id;
};

struct Cluster {
    int id;
    double profit;
    std::vector<int> vertices;
    BestInsertion best_vertex_in_cluster(const Solution& sol) const;
};

struct Solution {
    std::vector<Vertex> tour;
    std::vector<int> visited_cluster_ids;
    double total_time = 0.0;
    double total_profit = 0.0;

    void evaluate();
};

struct MoveResult {
    int cluster_added = -1;
    int vertex_removed = -1;
    int add_vertex_id = -1;
    int insert_pos = -1;
    double delta_time = 0.0;
    double delta_profit = 0.0;
    bool is_valid = false;
    int cluster_removed = -1;
};



const std::vector<std::vector<double>>& getTimes();
const std::vector<Cluster>& getClusters();
const std::vector<Vertex>& getVertices();
const double& getTmax();

// --- Setter
void setTimes(const std::vector<std::vector<double>>& input);
void setClusters(const std::vector<Cluster>& input);
void setVertices(const std::vector<Vertex>& input);
void setTmax(const double& input);


#endif //HEA_DATA_H

