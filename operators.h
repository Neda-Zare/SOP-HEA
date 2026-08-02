//
// Created by admin on 8/4/2025.
//

#ifndef HEA_OPERATORS_H
#define HEA_OPERATORS_H
#include "data.h"



void op_add(Solution& sol, int cluster_id, int add_vertex_id, int position, double deltaTime);
void op_delete( Solution& sol, int vertex_index);
void op_interchange(Solution& sol, int vertex_index, int new_cluster_id, int add_vertex_id, int position, double deltaTime, double deltaProfit);
#endif //HEA_OPERATORS_H
