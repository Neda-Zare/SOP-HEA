//
// Created by admin on 7/23/2025.
//
#include "data.h"

static std::vector<std::vector<double>> t;
static std::vector<Cluster> clusters;
static std::vector<Vertex> vertices;
static double Tmax;


const std::vector<Cluster>& getClusters() {
    return clusters;
}

const std::vector<Vertex>& getVertices() {
    return vertices;
}

const std::vector<std::vector<double>>& getTimes(){
    return t;
}
const double& getTmax(){
    return Tmax;
}


void setClusters(const std::vector<Cluster>& input) {
    clusters = input;
}

void setVertices(const std::vector<Vertex>& input) {
    vertices = input;
}
void setTimes(const std::vector<std::vector<double>>& input){
    t = input;
}
void setTmax(const double& input){
    Tmax = input;
}


void Solution::evaluate() {
    total_time = 0.0;
    total_profit = 0.0;
    visited_cluster_ids.clear();
    std::unordered_set<int> seen_cluster_ids;


    // sum of path time
    for (size_t i = 0; i < tour.size() - 1; ++i) {
        int u = tour[i].id;
        int v = tour[i + 1].id;
        total_time += t[u][v];
    }


     // extract unique clusters
    for (const auto& vertex : tour) {
        if (seen_cluster_ids.insert(vertex.cluster_id).second) {
            // first time that this cluster has seen

            visited_cluster_ids.push_back(vertex.cluster_id);
            total_profit += clusters[vertex.cluster_id].profit;

        }
    }


}


BestInsertion Cluster::best_vertex_in_cluster(const Solution &sol) const {
    double best_extra_cost = 1e9;
    int best_v = -1;
    int best_pos = -1;

    for (int v : vertices) {
        for (size_t i = 0; i < sol.tour.size() - 1; ++i) {
            const auto& u = sol.tour[i];
            const auto& w = sol.tour[i + 1];
            double extra = t[u.id][v] + t[v][w.id] - t[u.id][w.id];

            if (extra < best_extra_cost) {
                best_extra_cost = extra;
                best_v = v;
                best_pos = i + 1;
            }
        }
    }
    return {best_v, best_pos, best_extra_cost};
}