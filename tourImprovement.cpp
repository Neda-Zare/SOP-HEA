//
// Created by admin on 8/13/2025.
//
#include <unordered_map>
#include <iostream>
#include "data.h"
#include "LKH.h"

Solution improve_with_DP(const Solution& sol) {
    const auto& times = getTimes();
    const auto& clusters = getClusters();

    // clusters order
    std::vector<int> cluster_order;
    cluster_order.reserve(sol.visited_cluster_ids.size());
    for (const auto& c : sol.visited_cluster_ids) {
        cluster_order.push_back(c);
    }

    int k = (int)cluster_order.size() - 1;


    std::unordered_map<int, double> dp_next, dp_curr;
    std::unordered_map<int, int> next_choice;


    int depot_id = sol.tour.front().id;
    int last_cluster = cluster_order[k];
    for (int v_id : clusters[last_cluster].vertices) {
        dp_next[v_id] = times[v_id][depot_id];
    }


    for (int i = k - 1; i >= 0; --i) {
        dp_curr.clear();
        int curr_cluster = cluster_order[i];
        int next_cluster = cluster_order[i + 1];

        for (int u_id : clusters[curr_cluster].vertices) {
            double best_cost = 1e18;
            int best_v = -1;

            for (int v_id : clusters[next_cluster].vertices) {
                double cost = times[u_id][v_id] + dp_next[v_id];
                if (cost < best_cost) {
                    best_cost = cost;
                    best_v = v_id;
                }
            }

            dp_curr[u_id] = best_cost;
            next_choice[u_id] = best_v;
        }

        dp_next = dp_curr;
    }

    // path rebuild
    Solution new_sol = sol;
    new_sol.tour.clear();

    // start of tour : depot
    int curr_v = depot_id;
    new_sol.tour.push_back(getVertices()[curr_v]);

    for (int i = 0; i < k; ++i) {
        curr_v = next_choice[curr_v];
        new_sol.tour.push_back(getVertices()[curr_v]);
    }

    // end of tour : depot
    new_sol.tour.push_back(getVertices()[depot_id]);

    //  total_time و total_profit update
    new_sol.evaluate();

    return new_sol;
}

Solution tourImprovement(const Solution& initial_sol) {
    Solution best_sol = initial_sol;
    bool improved = true;
    int iter = 0;

    auto isBetter = [](const Solution& cand, const Solution& base) {
        return cand.total_time < base.total_time;
    };

    while (improved) {
        improved = false;
        ++iter;

//        std::cout << "\n[TourImprovement] Iteration " << iter
//                  << " | Start Profit=" << best_sol.total_profit
//                  << " | Time=" << best_sol.total_time << "\n";


        // step 1 : Dynamic Programming
        Solution dp_sol = improve_with_DP(best_sol);
        if (dp_sol.total_time <= getTmax() && isBetter(dp_sol, best_sol)) {
//            std::cout << "[DP] Improved from (P=" << best_sol.total_profit
//                      << ", T=" << best_sol.total_time << ") → (P=" << dp_sol.total_profit
//                      << ", T=" << dp_sol.total_time << ")\n";
            best_sol = dp_sol;
            improved = true;
        } else {
//            std::cout << "[DP] No improvement (P=" << dp_sol.total_profit
//                      << ", T=" << dp_sol.total_time << ")\n";
        }

        // step 2 :Lin-Kernighan Heuristic
        Solution lkh_sol = runLKH(best_sol);
        if (lkh_sol.total_time <= getTmax() && isBetter(lkh_sol, best_sol)) {
//            std::cout << "[LKH] Improved from (P=" << best_sol.total_profit
//                      << ", T=" << best_sol.total_time << ") → (P=" << lkh_sol.total_profit
//                      << ", T=" << lkh_sol.total_time << ")\n";
            best_sol = lkh_sol;
            improved = true;
        } else {
//            std::cout << "[LKH] No improvement (P=" << lkh_sol.total_profit
//                      << ", T=" << lkh_sol.total_time << ")\n";
        }
    }



    return best_sol;
}
