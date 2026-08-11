#pragma once 
#include "network.h"
void forward_prop(network *net,int inp,int n_hidden,int n_output);
double ReLu(double sum);
double sigmoid(double x);
