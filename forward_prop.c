#include "forward_prop.h"
#include<math.h>
double ReLu(double sum)
{
	if(sum>0.0) return sum;
	return 0.0;
}

double sigmoid(double x) {
    return 1.0 / (1.0 + exp(-x));
}

void forward_prop(network *net,int inp,int n_hidden,int n_output)
{

	for(int i=0;i<n_hidden;++i)
	{
		double sum=0.0;
		for(int j=0;j<inp;++j)
		{
			sum+=net->weight_ih[j][i]*net->input[j];
		}
		sum += net->bias_h[i];
		net->hidden[i]=ReLu(sum);
	}
	
	
	for(int i=0;i<n_output;++i)
	{
		double sum=0.0;
		for(int j=0;j<n_hidden;++j)
		{
			sum+=net->weight_ho[j][i]*net->hidden[j];
		}
		sum += net->bias_o[i];
		net->output[i]=sigmoid(sum);
	}
}

