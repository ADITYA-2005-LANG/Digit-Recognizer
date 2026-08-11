#include <android/log.h>
#include <unistd.h>

#define LOG_TAG "MNIST_C_DEBUG"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

void load_weights_biases(network *net, int n_input, int n_hidden, int n_output)
{
    FILE *f = NULL;
    
    // Check bias_h.bin
    if ((f = fopen("bias_h.bin", "rb")) != NULL) {
        fread(net->bias_h, sizeof(double), n_hidden, f);
        fclose(f);
        LOGI("Successfully loaded bias_h.bin");
    } else {
        LOGE("Failed to open bias_h.bin! Error: %s", strerror(errno));
    }

    // Check bias_o.bin
    if ((f = fopen("bias_o.bin", "rb")) != NULL) {
        fread(net->bias_o, sizeof(double), n_output, f);
        fclose(f);
        LOGI("Successfully loaded bias_o.bin");
    } else {
        LOGE("Failed to open bias_o.bin! Error: %s", strerror(errno));
    }

    // Check weight_ho.bin
    if ((f = fopen("weight_ho.bin", "rb")) != NULL) {
        for(int i = 0; i < n_hidden; ++i) fread(net->weight_ho[i], sizeof(double), n_output, f);
        fclose(f);
        LOGI("Successfully loaded weight_ho.bin");
    } else {
        LOGE("Failed to open weight_ho.bin! Error: %s", strerror(errno));
    }

    // Check weight_ih.bin
    if ((f = fopen("weight_ih.bin", "rb")) != NULL) {
        for(int i = 0; i < n_input; ++i) fread(net->weight_ih[i], sizeof(double), n_hidden, f);
        fclose(f);
        LOGI("Successfully loaded weight_ih.bin");
    } else {
        LOGE("Failed to open weight_ih.bin! Error: %s", strerror(errno));
    }
}

int predict_digit(const double arr[784])
{
    int n_hidden = 400;
    int n_input = 28 * 28;
    static network *net = NULL;
    int n_output = 10;

    if (net == NULL)
    {
        LOGI("Initializing network components...");
        
        #ifdef __ANDROID__
        char *app_dir = getenv("ANDROID_PRIVATE");
        if (app_dir != NULL) {
            LOGI("Found ANDROID_PRIVATE environment variable: %s", app_dir);
            int chdir_res = chdir(app_dir);
            if (chdir_res == 0) {
                char cwd[1024];
                getcwd(cwd, sizeof(cwd));
                LOGI("Successfully changed working directory to: %s", cwd);
            } else {
                LOGE("Failed to change directory to %s! Error: %s", app_dir, strerror(errno));
            }
        } else {
            LOGE("ANDROID_PRIVATE environment variable is NULL!");
        }
        #endif

        net = create_network(n_hidden, n_output, n_input);
        if (net == NULL) {
            LOGE("CRITICAL: Network memory allocation (malloc) failed!");
            return -1;
        }
        LOGI("Network allocated successfully in memory.");

        load_weights_biases(net, n_input, n_hidden, n_output);
    }

    if (net == NULL || net->input == NULL) {
        LOGE("Execution halted: Net or Input pointer is NULL.");
        return -1;
    }

    for (int i = 0; i < n_input; i++) {
        net->input[i] = (double)(arr[i]);
    }
    
    forward_prop(net, n_input, n_hidden, n_output);

    double r = 0.0;
    int i = -1;
    for (int k = 0; k < n_output; ++k) {
        if (net->output[k] > r) {
            r = net->output[k];
            i = k;
        }
    }
    
    LOGI("Prediction completed successfully. Predicted digit: %d", i);
    return i;
}
