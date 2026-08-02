//
// Created by admin on 8/10/2025.
//
#include <random>
#include "data.h"
#include "operators.h"
#include <unordered_set>
#include <iostream>



void new_best_N1_add( Solution& sol) {
    const std::vector<Cluster>& clusters = getClusters();
    MoveResult best;

    double best_value = -1e9;

    std::vector<char> visited(clusters.size(), 0);
    for (const auto c : sol.visited_cluster_ids)
        visited[c] = 1;

    for (const auto& c : clusters) {
        if (c.id == 0 || visited[c.id]) continue;


        BestInsertion ins = c.best_vertex_in_cluster(sol);

        double val = sol.total_profit + clusters[c.id].profit;
        if (val > best_value) {
            best_value = val;
            best = {c.id, -1, ins.vertex, ins.position,ins.extra_cost, c.profit, true};
        }
    }
    if(best.cluster_added!= -1){
        op_add(sol, best.cluster_added, best.add_vertex_id, best.insert_pos, best.delta_time);
    }
}


void new_best_N3_interchange( Solution& sol) {
    const std::vector<Cluster>& clusters = getClusters();
    const std::vector<std::vector<double>>& t = getTimes();
    MoveResult best;

    // visited clusters
    std::vector<char> visited(clusters.size(), 0);
    for (int cid : sol.visited_cluster_ids)
        visited[cid] = 1;

    double best_value = -1e9;


    for (int i = 1; i + 1 < sol.tour.size(); ++i) {
        int old_cid = sol.tour[i].cluster_id;
        if (old_cid == 0) continue; // depot حذف نشه

        const Cluster& old_cluster = clusters[old_cid];


        int u = sol.tour[i - 1].id;
        int w = sol.tour[i + 1].id;

        double remove_cost = t[u][w] - t[u][sol.tour[i].id] - t[sol.tour[i].id][w];
        double remove_profit = -old_cluster.profit;


        for (const auto& c_new : clusters) {
            if (c_new.id == 0 || visited[c_new.id]) continue;



            Solution temp = sol;
            op_delete(temp, i);


            BestInsertion ins = c_new.best_vertex_in_cluster(temp);
            if (ins.vertex == -1) continue;

            double delta_time = remove_cost + ins.extra_cost;
            double delta_profit = remove_profit + c_new.profit;

            double value = delta_profit;
            if (value > best_value ) {
                best_value = value;
                best = {c_new.id, i, ins.vertex, ins.position, delta_time, delta_profit, true};


            }
        }
    }

    if(best.vertex_removed != -1 && best.insert_pos != -1 && best.cluster_added != -1 && best.add_vertex_id !=-1){
        op_interchange(sol, best.vertex_removed, best.cluster_added, best.add_vertex_id, best.insert_pos, best.delta_time, best.delta_profit);
    }
}


 //Random ADD
void random_N1_add( Solution& sol) {

    const std::vector<Cluster>& clusters = getClusters();

    // unvisited clusters
    std::unordered_set<int> visited_ids;
    for (const auto& c : sol.visited_cluster_ids)
        visited_ids.insert(c);

    std::vector<int> candidates;
    for (const auto& cluster : clusters) {
        if (!visited_ids.count(cluster.id) && cluster.id != 0)
            candidates.push_back(cluster.id);
    }
    if (!candidates.empty()) {
        // random cluster
        std::mt19937 rng(std::random_device{}());
        int cid = candidates[rng() % candidates.size()];
        op_add(sol, cid,-1,-1,-1);
    }



}

// Random DELETE
void random_N2_delete( Solution& sol) {
    if (sol.tour.size() > 2) {
        std::mt19937 rng(std::random_device{}());

        int vidx = 1 + (rng() % (sol.tour.size() - 2));
        op_delete(sol, vidx);
    }


}

 //Random INTERCHANGE
void random_N3_interchange(Solution& sol) {
    const std::vector<Cluster>& clusters = getClusters();


    if (sol.tour.size() > 2) {
        std::mt19937 rng(std::random_device{}());
        int vidx = 1 + (rng() % (sol.tour.size() - 2));
        int old_cid = sol.tour[vidx].cluster_id;

        std::unordered_set<int> visited_ids;
        for (const auto& c : sol.visited_cluster_ids)
            visited_ids.insert(c);

        std::vector<int> candidates;
        for (const auto& cluster : clusters) {
            if (!visited_ids.count(cluster.id) && cluster.id != 0)
                candidates.push_back(cluster.id);
        }
        if (!candidates.empty()) {
            int new_cid = candidates[rng() % candidates.size()];
            op_interchange(sol, vidx, new_cid,-1,-1,-1,-1);
        }

    }



}



Solution mutation(Solution offspring, int eta) {

    double Tmax = getTmax();

    std::mt19937 rng(std::random_device{}());

    for (int i = 0; i < eta; ++i) {
        int move_type = rng() % 2; // 0 = ADD, 1 = INTERCHANGE

        if (move_type == 0) {
            //new_best_N1_add(offspring);
            random_N1_add(offspring);
        } else {
            random_N3_interchange(offspring);
            //new_best_N3_interchange(offspring);
        }
    }

    // اگر محدودیت Tmax نقض شد، تا برطرف شدنش دیلیت می‌زنیم
    while (offspring.total_time > Tmax && offspring.tour.size() > 2) {
        random_N2_delete(offspring);
    }


    return offspring;
}
