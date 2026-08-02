#include <iostream>
#include <random>
#include <algorithm>
#include <chrono>
#include <fstream>
#include "data.h"
#include "SOPParser.h"
#include "initializer.h"
#include "localSearch.h"
#include "crossover.h"
#include "mutation.h"
#include "GTSPSolver.h"


void populationUpdate(const Solution& S, std::vector<Solution>& population) {
    if (isInPopulation(S, population)) return; // شرط S ∉ P


    auto worst_it = std::max_element(population.begin(), population.end(),
                                     [](const Solution& a, const Solution& b) {
                                         if (a.total_profit != b.total_profit)
                                             return a.total_profit < b.total_profit;
                                         return a.total_time > b.total_time;
                                     });

    const Solution& Sw = *worst_it;

    // condition 1
    if (S.total_profit > Sw.total_profit) {
        *worst_it = S;
        return;
    }

    // condition 2
    if (S.total_profit == Sw.total_profit && S.total_time < Sw.total_time) {
        *worst_it = S;
    }
}

bool notDiverse(const Solution& p1, const Solution& p2) {

    int totalClusters = std::min(p1.visited_cluster_ids.size(), p2.visited_cluster_ids.size());

    if (totalClusters == 0) return false;


    int commonCount = 0;
    std::unordered_set<int> clusters_p1;
    for (const auto& c : p1.visited_cluster_ids) {
        clusters_p1.insert(c);
    }

    for (const auto& c : p2.visited_cluster_ids) {
        if (clusters_p1.count(c)) {
            commonCount++;
        }
    }

    double commonRatio = static_cast<double>(commonCount) / static_cast<double>(totalClusters);
    return commonRatio > 0.8; // low diversity
}




int main() {

    std::string current_sop_filename = "80rd400_T40_p1.sop";
    std::string path = "/mnt/c/Users/admin/Downloads/InstancesSOP/";
    std::string full_path = path + current_sop_filename;
    parseSOP(full_path);


    // parameters
    int population_size = 5;
    int L = 400;
    int uc = 30;
    int up = 5;
    double alpha = 0.05;
    int eta = 5;
    int n = getVertices().size();
    int m = getClusters().size();

    double time_limit_seconds = (static_cast<double>(m) * n) / 1000.0;

    for (int i = 1; i < 21; i++) {
        auto real_start_time = std::chrono::steady_clock::now();
        static std::mt19937 rng(std::random_device{}());
        std::vector<Solution> population = Initial_Population(population_size);

        // Local Refinement on initial population
        for (auto &sol: population) {
            sol = localRefinement(sol, L, uc, up, alpha);
        }

        // best initial solution
        Solution bestSolution = *std::max_element(
                population.begin(),
                population.end(),
                [](const Solution &a, const Solution &b) {
                    if (a.total_profit != b.total_profit)
                        return a.total_profit < b.total_profit;
                    return a.total_time > b.total_time;
                }
        );

        // main loop


        std::uniform_int_distribution<size_t> dist(0, population.size() - 1);

        int iteration = 1;
        auto start_time = std::chrono::steady_clock::now();
        while (true) {
            auto now = std::chrono::steady_clock::now();
            double elapsed = std::chrono::duration<double>(now - start_time).count();
            if (elapsed >= time_limit_seconds) {
                break;
            }

            std::cout << "\n================== ITERATION " << iteration << " ==================\n";

            // choose parents
            size_t idx1 = dist(rng);
            size_t idx2 = dist(rng);
            while (idx2 == idx1) {
                idx2 = dist(rng);
            }
            std::cout << "[Randomly select]\n";
            std::cout << "parent1 ";
            for (const auto& v : population[idx1].tour) {
                std::cout << v.id << " ";
            }
            std::cout<<"(profit=" << population[idx1].total_profit
                     << ", time=" << population[idx1].total_time <<")\n";
            std::cout << "parent2 ";
            for (const auto& v : population[idx2].tour) {
                std::cout << v.id << " ";
            }
            std::cout<<"(profit=" << population[idx2].total_profit
                     << ", time=" << population[idx2].total_time <<")\n";


            // crossover
            auto [o1, o2] = cluster_based_crossover(population[idx1], population[idx2]);
            std::vector<Solution> children = {o1, o2};
            std::cout << "[Crossover] Produced 2 children:\n";

            // processing of offsprings
            int child_id = 1;
            for (auto &child: children) {
                std::cout << "o" << child_id << ":  ";
                for (const auto &v: child.tour) {
                    std::cout << v.id << " ";
                }
                std::cout<<"(profit=" << child.total_profit
                         << ", time=" << child.total_time <<")\n";

                // diversity check
                if (notDiverse(population[idx1], population[idx2])) {
                    child = mutation(child, eta);
                    std::cout << "      [Mutation] Applied on o"  << child_id << ": ";
                    for (const auto& v : child.tour) {
                        std::cout << v.id << " ";
                    }
                    std::cout<<"(profit=" << child.total_profit
                             << ", time=" << child.total_time <<")\n";


                }
                else {
                    std::cout << "      [Mutation] Skipped (parents diverse enough)\n";
                }

                std::cout << "      [LocalRefinement] on o" << child_id<<" ";
                    child = localRefinement(child, L, uc, up, alpha);
                std::cout<<"      ";
                for (const auto& v : child.tour) {
                    std::cout << v.id << " ";
                }
                std::cout<<"(profit=" << child.total_profit
                         << ", time=" << child.total_time <<")\n";




                    if ((child.total_profit > bestSolution.total_profit) ||
                        (child.total_profit == bestSolution.total_profit &&
                         child.total_time < bestSolution.total_time)) {
                    std::cout << "      [BestSolution] Updated! Old (profit=" << bestSolution.total_profit
                              << ", time=" << bestSolution.total_time << ") -> "
                              << "New (profit=" << child.total_profit << ", time=" << child.total_time << ")\n";
                        bestSolution = child;
                    }

                    // population update
                    populationUpdate(child, population);
                std::cout << "      [Population] o" << child_id << " inserted into population.\n";

                    child_id++;
                }
                iteration++;
            }


        std::cout << "\nBest Solution:\n";
        for (const auto& v : bestSolution.tour) {
            std::cout << v.id << " ";
        }
        std::cout << "\nTotal time: " << bestSolution.total_time
                  << " | Total profit: " << bestSolution.total_profit << "\n";

            auto time_now = std::chrono::steady_clock::now();
            double total_time = std::chrono::duration<double>(time_now - real_start_time).count();
            std::ofstream result_file("result.txt", std::ios::app);

            if (result_file.is_open()) {
                if(i==1){
                    result_file << "\n";
                }
                result_file << "File: " << current_sop_filename << ", run " << i << ", Best Profit: "
                            << bestSolution.total_profit << ", Total Time: " << total_time << std::endl;
                result_file.close();
            } else {
                std::cerr << "Unable to open result.txt for writing!" << std::endl;
            }
        }


        return 0;
}




