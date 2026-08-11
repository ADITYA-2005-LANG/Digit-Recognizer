#include "create_network.h"
#include "network.h"

#include <stdlib.h>
#include <time.h>
#include <math.h>

network *create_network(int n_hidden,int n_output,int n_input)
{
	network *net=malloc(sizeof(network));
	net->input=(double*)malloc(sizeof(double)*n_input);
	net->output=(double*)malloc(sizeof(double)*n_output);
	net->hidden=(double*)malloc(sizeof(double)*n_hidden);
	net->weight_ih=(double**)malloc(sizeof(double*)*n_input);
	for(int k=0;k<n_input;++k) net->weight_ih[k]=malloc(sizeof(double)*n_hidden);
	net->weight_ho=(double**)malloc(sizeof(double*)*n_hidden);
	for(int k=0;k<n_hidden;++k) net->weight_ho[k]=malloc(sizeof(double)*n_output);
	net->error_o=malloc(sizeof(double)*n_output);
	net->error_h=malloc(sizeof(double)*n_hidden);
	net->delta_ih=(double**)malloc(sizeof(double*)*n_input);
	for(int k=0;k<n_input;++k) net->delta_ih[k]=malloc(sizeof(double)*n_hidden);
	net->delta_ho=(double**)malloc(sizeof(double*)*n_hidden);
	for(int k=0;k<n_hidden;++k) net->delta_ho[k]=malloc(sizeof(double)*n_output);
	net->target = (double*)malloc(sizeof(double) * n_output);
	net->bias_h=(double*)malloc(sizeof(double)*n_hidden);
	net->bias_o=(double*)malloc(sizeof(double)*n_output);
	srand(time(NULL));
	for(int k=0;k<n_hidden;++k) net->bias_h[k]=0.0;
	for(int k=0;k<n_output;++k) net->bias_o[k]=0.0;
	double scale_ih = sqrt(2.0 / n_input);
	for(int i=0;i<n_input;++i)
	{
		for(int j=0;j<n_hidden;++j)
		{
			net->weight_ih[i][j]=(((double)(rand())/RAND_MAX)*2.0-1.0)*scale_ih;
			net->delta_ih[i][j]=0.0;
		}
	}
	double scale_ho = sqrt(2.0 / n_hidden);
	for(int i=0;i<n_hidden;++i)
	{
		for(int j=0;j<n_output;++j) 
		{
			net->weight_ho[i][j]=(((double)(rand())/RAND_MAX)*2.0-1.0)*scale_ho;
			net->delta_ho[i][j]=0.0;
		}
	}
	return net;
}

