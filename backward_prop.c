
#include "backward_prop.h"

void backward_prop(network *net,int input,int hidden,int output)
{
	for(int i=0; i<output; ++i)
	{
		net->error_o[i]=net->output[i]*(1.0-net->output[i])*(net->target[i] - net->output[i]);
	}
	for(int i=0;i<hidden;++i)
	{
		double sum=0.0;
		for(int j=0;j<output;++j)
		{
			sum += net->weight_ho[i][j] * net->error_o[j];

		}
		net->error_h[i] = (net->hidden[i] > 0.0) ? sum : 0.0;
	}
}
