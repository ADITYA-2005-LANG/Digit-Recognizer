
#include "gradient_descent.h"
void gradient_descent(network *net,int input,int hidden,int output,double eta,double mom)
{
	for(int i=0;i<input;++i)
	{
		for(int j=0;j<hidden;++j)
		{
			double delta=eta*net->error_h[j]*net->input[i]+mom*net->delta_ih[i][j];
			net->weight_ih[i][j]+=delta;
			net->delta_ih[i][j]=delta;
		}
	}
	
	for(int j = 0; j < hidden; ++j) {
        net->bias_h[j] += eta * net->error_h[j];
    }
    
	for(int i=0;i<hidden;++i)
	{
		for(int j=0;j<output;++j)
		{
			double delta=eta*net->error_o[j]*net->hidden[i]+mom*net->delta_ho[i][j];
			net->weight_ho[i][j]+=delta;
			net->delta_ho[i][j]=delta;
		}
	}
	 for(int j = 0; j < output; ++j) {
        net->bias_o[j] += eta * net->error_o[j];
    }
}
