//
// Created by admin on 8/6/2025.
//

// ✅ N1: Add Operator
#include <unordered_map>
#include <iostream>
#include <algorithm>
#include "data.h"
#include "random"
#include "operators.h"
#include "tourImprovement.h"

const std::vector<Cluster>& clusters = getClusters();
const std::vector<Vertex>& vertices = getVertices();
const std::vector<std::vector<double>>& t = getTimes();

void apply_move(Solution& sol, const MoveResult& mv) {
    if (!mv.is_valid) return;


    if(mv.vertex_removed != -1 && mv.insert_pos != -1 && mv.cluster_added != -1 && mv.add_vertex_id !=-1){
        op_interchange(sol, mv.vertex_removed, mv.cluster_added, mv.add_vertex_id, mv.insert_pos, mv.delta_time, mv.delta_profit);
    }
    else{
        if(mv.vertex_removed != -1){
            op_delete(sol, mv.vertex_removed);
        }
        else{
            if(mv.cluster_added!= -1){
                op_add(sol, mv.cluster_added, mv.add_vertex_id, mv.insert_pos, mv.delta_time);
            }
        }
    }

}

double evaluate_solution(const double& time, const double& profit , bool use_penalty,
                         double Tmax, double phi) {
    if (!use_penalty) {
        if (time > Tmax) return -1e9; // impossible solution
        return profit;
    }
    double excess = std::max(time - Tmax, 0.0);
    return profit - phi * excess; //  Infeasible
}



MoveResult best_N1_add(const Solution& sol, double Tmax, double phi,
                       bool use_penalty,
                       const std::vector<int>& tabu_list,
                       int current_iter, const double best_so_far) {
    MoveResult best;

    double best_value = -1e9;

    std::vector<char> visited(clusters.size(), 0);
    for (const auto c : sol.visited_cluster_ids)
        visited[c] = 1;

    for (const auto& c : clusters) {
        if (c.id == 0 || visited[c.id]) continue;


        bool is_tabu = tabu_list[c.id] > current_iter;
        bool aspiration = c.profit + sol.total_profit > best_so_far;
        if (is_tabu && !aspiration) continue;


        BestInsertion ins = c.best_vertex_in_cluster(sol);

        double val = evaluate_solution(sol.total_time + ins.extra_cost, sol.total_profit + clusters[c.id].profit, use_penalty, Tmax, phi);
        if (val > best_value) {
            best_value = val;
            best = {c.id, -1, ins.vertex, ins.position,ins.extra_cost, c.profit, true, -1};
        }
    }
    return best;
}






MoveResult best_N2_delete(const Solution& sol, double Tmax, double phi,
                          bool use_penalty,
                          const std::vector<int>& tabu_list,
                          int current_iter, const double best_so_far) {
    MoveResult best;
    double best_value = -1e9;

    for (int i = 1; i + 1 < sol.tour.size(); ++i) {
        int cid = sol.tour[i].cluster_id;
        if (cid == 0) continue;

        bool is_tabu = tabu_list[cid] > current_iter;
        bool aspiration = sol.total_profit - clusters[cid].profit > best_so_far;
        if (is_tabu && !aspiration) continue;

        int u = sol.tour[i-1].id;
        int v = sol.tour[i].id;
        int w = sol.tour[i+1].id;
        double delta_time = t[u][w] - t[u][v] - t[v][w];
        double delta_profit = -clusters[cid].profit;

        double val = evaluate_solution(sol.total_time + delta_time, sol.total_profit + delta_profit,use_penalty, Tmax, phi);
        if (val > best_value && sol.tour.size() > 3) {
            best_value = val;
            best = {-1, i, -1, -1, delta_time, delta_profit, true, cid};
        }
    }
    return best;
}



MoveResult best_N3_interchange(const Solution& sol, double Tmax,
                               const std::vector<int>& tabu_list,
                               int current_iter, const double best_so_far) {
    MoveResult best;



    // list of visited clusters
    std::vector<char> visited(clusters.size(), 0);
    for (int cid : sol.visited_cluster_ids)
        visited[cid] = 1;

    double best_value = -1e9;

    // choose a vertex for delete
    for (int i = 1; i + 1 < sol.tour.size(); ++i) {
        int old_cid = sol.tour[i].cluster_id;
        if (old_cid == 0) continue; // depot حذف نشه

        const Cluster& old_cluster = clusters[old_cid];

        // temporary delete
        int u = sol.tour[i - 1].id;
        int w = sol.tour[i + 1].id;

        double remove_cost = t[u][w] - t[u][sol.tour[i].id] - t[sol.tour[i].id][w];
        double remove_profit = -old_cluster.profit;

        // best vertex and best position for each unvisited cluster
        for (const auto& c_new : clusters) {
            if (c_new.id == 0 || visited[c_new.id]) continue;


            bool is_tabu_old = tabu_list[old_cid] > current_iter;
            bool is_tabu_new = tabu_list[c_new.id] > current_iter;
            double delta_profit_only = c_new.profit - old_cluster.profit;
            bool aspiration = sol.total_profit + delta_profit_only > best_so_far;
            if ((is_tabu_old || is_tabu_new) && !aspiration) continue;


            Solution temp = sol;
            op_delete(temp, i);

            // best add
            BestInsertion ins = c_new.best_vertex_in_cluster(temp);
            if (ins.vertex == -1) continue; // no valid add

            double delta_time = remove_cost + ins.extra_cost;
            double delta_profit = remove_profit + c_new.profit;

            double value = delta_profit;
            if (value > best_value && sol.total_time + delta_time < Tmax) {
                best_value = value;
                 best = {c_new.id, i, ins.vertex, ins.position, delta_time, delta_profit, true, old_cid};


            }
        }
    }

    return best;
}


template <bool Infeasible>
Solution local_search_core(const Solution& S0, int L, int uc, int up, double alpha) {
    Solution S = S0;
    Solution S_best = S0;

    const int m = getClusters().size();
    const double Tmax = getTmax();

    std::vector<int> tabu_list(m, 0);

    // RNG
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> rand_dist(0, 9);

    int iter = 0;
    int no_improve = 0;

    double phi = Infeasible ? (S.total_profit / std::max(1.0, S.total_time)) : 0.0;
    int consecutive_feasible = 0, consecutive_infeasible = 0;

    while (no_improve < L) {

        MoveResult N1 = best_N1_add(S, Tmax, phi, Infeasible, tabu_list, iter, S_best.total_profit);
        MoveResult N2 = best_N2_delete(S, Tmax, phi, Infeasible, tabu_list, iter, S_best.total_profit);
        MoveResult N3;
        if constexpr (!Infeasible) {
            N3 = best_N3_interchange(S, Tmax, tabu_list, iter, S_best.total_profit);
        }
        if(!(N1.is_valid || N2.is_valid || N3.is_valid)){
            break;
        }
        // best move
        MoveResult best_move;
        double best_value = -1e9;

        for (const auto& mv : {N1, N2, N3}) {
            if (!mv.is_valid) continue;

            double val = Infeasible ? (S.total_profit + mv.delta_profit - phi * (S.total_time + mv.delta_time - Tmax))
                                    : S.total_profit + mv.delta_profit;

            if (val > best_value) {
                best_value = val;
                best_move = mv;
            }
        }

        if (!best_move.is_valid) break;


        apply_move(S, best_move);

        // tabu update
        int tenure = static_cast<int>(alpha * m) + rand_dist(rng);
        if (best_move.cluster_added != -1) tabu_list[best_move.cluster_added] = iter + tenure;
        if (best_move.cluster_removed != -1) tabu_list[best_move.cluster_removed] = iter + tenure;



        ++iter;
        ++no_improve;

        //  Tour Improvement
        if (uc > 0 && iter % uc == 0) {
            S = tourImprovement(S);
        }

        //  infeasible
        if constexpr (Infeasible) {
            if (S.total_time <= Tmax) {
                consecutive_feasible++;
                consecutive_infeasible = 0;
            } else {
                consecutive_infeasible++;
                consecutive_feasible = 0;
            }

            if (up > 0 && iter % up == 0) {
                if (consecutive_feasible == up) {
                    phi *= 0.5;
                    consecutive_feasible = 0;
                }
                if (consecutive_infeasible == up) {
                    phi *= 2.0;
                    consecutive_infeasible = 0;
                }
            }
        }

        // best solution update
        if ((!Infeasible && S.total_profit > S_best.total_profit) ||
            (Infeasible && S.total_time <= Tmax && S.total_profit > S_best.total_profit)) {
            S_best = S;
            no_improve = 0;
        }
    }

    return S_best;
}


Solution feasible_local_search(const Solution& S0, int L, int uc, double alpha) {
    return local_search_core<false>(S0, L, uc, /*up=*/0, alpha);
}

Solution infeasible_local_search(const Solution& S0, int L, int uc, int up, double alpha) {
    return local_search_core<true>(S0, L, uc, up, alpha);
}

Solution localRefinement(Solution& sol, int L, int uc, int up, double alpha) {
    Solution S_best = feasible_local_search(sol, L, uc, alpha);
    return infeasible_local_search(S_best, L, uc, up, alpha);
}