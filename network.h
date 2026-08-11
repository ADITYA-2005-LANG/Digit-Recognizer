#pragma once
#include<stdio.h>
typedef struct 
{
	double *input;
	double *hidden;
	double *output;
	double *target;
	double **weight_ih;
	double **weight_ho;
	double *error_o;
	double *error_h;
	double **delta_ih;
	double **delta_ho;
	double *bias_o;
	double *bias_h;
} network;

