//
// Created by admin on 7/23/2025.
//

#ifndef HEA_INITIALIZER_H
#define HEA_INITIALIZER_H


#include "data.h"


std::vector<Solution> Initial_Population(int population_size);

void greedy_completion(Solution& sol);
bool isInPopulation(const Solution& sol, const std::vector<Solution>& population);

#endif //HEA_INITIALIZER_H
