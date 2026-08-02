//
// Created by admin on 8/4/2025.
//
#include "data.h"
#include "initializer.h"
#include "iostream"



void op_add(Solution& sol, int cluster_id, int add_vertex_id, int position, double deltaTime) {
    const std::vector<Cluster>& clusters = getClusters();
    const std::vector<Vertex>& vertices = getVertices();
    if(add_vertex_id != -1 && position != -1){
        sol.tour.insert(sol.tour.begin() + position, vertices[add_vertex_id]);
        sol.visited_cluster_ids.insert(sol.visited_cluster_ids.begin() + position, vertices[add_vertex_id].cluster_id);
        sol.total_profit += clusters[vertices[add_vertex_id].cluster_id].profit;
        sol.total_time += deltaTime;
    }
    else{
        BestInsertion ins = clusters[cluster_id].best_vertex_in_cluster(sol);
        if (ins.vertex != -1) {
            sol.tour.insert(sol.tour.begin() + ins.position, vertices[ins.vertex]);
            sol.visited_cluster_ids.insert(sol.visited_cluster_ids.begin() + ins.position, vertices[ins.vertex].cluster_id);
            sol.total_profit += clusters[vertices[ins.vertex].cluster_id].profit;
            sol.total_time += ins.extra_cost;

        }
    }

}




void op_delete(Solution& sol, int vertex_index) {
    const std::vector<Cluster>& clusters = getClusters();
    const std::vector<std::vector<double>>& t = getTimes();

    if (vertex_index > 0 && vertex_index < (int)sol.tour.size() - 1) { // exclude depot
        sol.total_profit -= clusters[sol.tour[vertex_index].cluster_id].profit;
        sol.total_time = sol.total_time - t[sol.tour[vertex_index - 1].id][sol.tour[vertex_index].id]
                         - t[sol.tour[vertex_index].id][sol.tour[vertex_index + 1].id]
                         + t[sol.tour[vertex_index - 1].id][sol.tour[vertex_index + 1].id];
        sol.tour.erase(sol.tour.begin() + vertex_index);
        sol.visited_cluster_ids.erase(sol.visited_cluster_ids.begin() + vertex_index);

    }
}


void op_interchange(Solution& sol, int removed_vertex, int new_cluster_id, int add_vertex_id, int position, double deltaTime, double deltaProfit) {

    const std::vector<Cluster>& clusters = getClusters();
    const std::vector<Vertex>& vertices = getVertices();
    const std::vector<std::vector<double>>& t = getTimes();

    if (removed_vertex > 0 && removed_vertex < (int)sol.tour.size() - 1){
        if(add_vertex_id != -1 && position != -1 && deltaTime != -1 && deltaProfit != -1){
            sol.total_time += deltaTime;
            sol.total_profit += deltaProfit;
            sol.tour.erase(sol.tour.begin() + removed_vertex);
            sol.visited_cluster_ids.erase(sol.visited_cluster_ids.begin() + removed_vertex);
            sol.tour.insert(sol.tour.begin() + position, vertices[add_vertex_id]);
            sol.visited_cluster_ids.insert(sol.visited_cluster_ids.begin() + position, vertices[add_vertex_id].cluster_id);
            sol.evaluate();
        }
        else{
            sol.total_profit -= clusters[sol.tour[removed_vertex].cluster_id].profit;
            sol.total_time = sol.total_time - t[sol.tour[removed_vertex - 1].id][sol.tour[removed_vertex].id]
                             - t[sol.tour[removed_vertex].id][sol.tour[removed_vertex + 1].id]
                             + t[sol.tour[removed_vertex - 1].id][sol.tour[removed_vertex + 1].id];
            sol.tour.erase(sol.tour.begin() + removed_vertex);
            sol.visited_cluster_ids.erase(sol.visited_cluster_ids.begin() + removed_vertex);

            // best vertex from new cluster
            BestInsertion ins = clusters[new_cluster_id].best_vertex_in_cluster(sol);
            if (ins.vertex != -1) {
                sol.tour.insert(sol.tour.begin() + ins.position, vertices[ins.vertex]);
                sol.visited_cluster_ids.insert(sol.visited_cluster_ids.begin() + ins.position, vertices[ins.vertex].cluster_id);
                sol.total_profit += clusters[vertices[ins.vertex].cluster_id].profit;
                sol.total_time += ins.extra_cost;

            }
        }

    }
}


