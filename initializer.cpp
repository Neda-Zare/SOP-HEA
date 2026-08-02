#include <vector>
#include <algorithm>
#include <random>
#include <iostream>
#include "data.h"
#include "GTSPSolver.h"
#include "tourImprovement.h"

bool isInPopulation(const Solution& sol, const std::vector<Solution>& population) {
    for (const auto& s : population) {
        if (s.tour.size() != sol.tour.size()) continue;
        bool same = true;
        for (size_t i = 0; i < s.tour.size(); ++i) {
            if (s.tour[i].id != sol.tour[i].id) {
                same = false;
                break;
            }
        }
        if (same) return true;
    }
    return false;
}

void greedy_completion(Solution& sol) {

    const auto& clusters = getClusters();
    const auto& vertices = getVertices();
    const double Tmax = getTmax();

    // create list of unvisited clusters (except depot)
    std::unordered_set<int> visited_ids;

    for (const auto& c : sol.visited_cluster_ids)
        visited_ids.insert(c);

    std::vector<int> remaining_clusters;
    for (const auto& cluster : clusters) {
        if (cluster.id != 0 && visited_ids.find(cluster.id) == visited_ids.end())
            remaining_clusters.push_back(cluster.id);
    }


    while (true) {
        double best_ratio = -1;
        int best_cluster = -1;
        BestInsertion best_insert{ -1, -1, 1e9 };

        // check all remaining clusters
        for (int cid : remaining_clusters) {
            const Cluster& c = clusters[cid];
            BestInsertion ins = c.best_vertex_in_cluster(sol);

            if (ins.vertex != -1 && sol.total_time + ins.extra_cost <= Tmax) {
                double ratio = c.profit / ins.extra_cost;
                if (ratio > best_ratio) {
                    best_ratio = ratio;
                    best_cluster = cid;
                    best_insert = ins;
                }
            }
        }


        if (best_cluster == -1)
            break;


        sol.tour.insert(sol.tour.begin() + best_insert.position, vertices[best_insert.vertex]);

        sol.evaluate();


        remaining_clusters.erase(
                std::remove(remaining_clusters.begin(), remaining_clusters.end(), best_cluster),
                remaining_clusters.end()
        );
    }
}




std::vector<Solution> Initial_Population(int population_size) {
    const auto& t = getTimes();
    const auto& clusters = getClusters();
    const auto& vertices = getVertices();
    const double Tmax = getTmax();
    std::vector<Solution> population;
    population.reserve(population_size);

    int numClusters = clusters.size();
    std::mt19937 rng(std::random_device{}());




    while (population.size() < population_size){


        // random selection 20% of clusters
        std::vector<int> cluster_ids;
        for (int i = 1; i < numClusters; ++i) cluster_ids.push_back(i);
        std::shuffle(cluster_ids.begin(), cluster_ids.end(), rng);

        int initial_clusters = std::max(2, (int)(0.2 * numClusters));
        initial_clusters --;
        initial_clusters = std::max(1, initial_clusters);

        std::vector<int> selected_clusters(cluster_ids.begin(),
                                           cluster_ids.begin() + initial_clusters);


        // add depot as first cluster
        selected_clusters.insert(selected_clusters.begin(), 0);



        Solution sol = runGLKH( selected_clusters);






        while (sol.total_time > Tmax) {

            int worst_cluster_id = -1;
            double min_profit = 1e9;
            for (const auto& c : sol.visited_cluster_ids) {
                if (c == 0) continue;
                if (clusters[c].profit < min_profit) {
                    min_profit = clusters[c].profit;
                    worst_cluster_id = c;
                }
            }

            if (worst_cluster_id == -1) break;

            sol.tour.erase(std::remove_if(sol.tour.begin(), sol.tour.end(), [&](const Vertex& v) {
                return v.cluster_id == worst_cluster_id;
            }), sol.tour.end());

        ;

            sol.evaluate();
        }


        greedy_completion(sol);

        sol = tourImprovement(sol);

        // add to population( if time< Tmax)
        if (sol.total_time <= Tmax && !isInPopulation(sol, population))
            population.push_back(sol);
    }

    return population;
}
