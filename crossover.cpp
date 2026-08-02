//
// Created by admin on 8/10/2025.
//
#include <iostream>
#include "data.h"
#include "initializer.h"
std::pair<Solution, Solution> cluster_based_crossover(const Solution& s1,
                                                      const Solution& s2) {
    const auto& clusters = getClusters();
    const auto& vertices = getVertices();


    // find common clusters between s1 and s2
    std::unordered_set<int> s2_clusters;

    for (const auto& c : s2.visited_cluster_ids)
        s2_clusters.insert(c);

    std::unordered_set<int> common_ids;

    for (const auto& c : s1.visited_cluster_ids)
        if (s2_clusters.count(c))
            common_ids.insert(c);

    // create o1 based on s1
    Solution o1;
    for (const auto& v : s1.tour) {
        if (common_ids.count(v.cluster_id)) {
            o1.tour.push_back(v);
        }
    }

    o1.evaluate();

    // create o2 based on s2
    Solution o2;
    for (const auto& v : s2.tour) {
        if (common_ids.count(v.cluster_id)) {
            o2.tour.push_back(v);
        }
    }

    o2.evaluate();



    // complete path with Greedy Completion
    greedy_completion(o1);
    greedy_completion(o2);

    return {o1, o2};
}