#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct 
{
    void *array;
    int count;
    int *dim_array;
    int data_type;
    int dim;
} file_info;

void reverse_bytes(unsigned char *bytes, int size) {
    for (int i = 0; i < size / 2; ++i) {
        unsigned char temp = bytes[i];
        bytes[i] = bytes[size - 1 - i];
        bytes[size - 1 - i] = temp;
    }
}

file_info* IDX_file_info(const char *str)
{
    file_info *file = (file_info*)malloc(sizeof(file_info));
    if (file == NULL) return NULL;
    file->array = NULL;
    file->dim_array = NULL;
    file->count = 0;

    FILE *f = fopen(str, "rb");
    if (f == NULL) {
        printf("Error: Could not open file.\n");
        free(file); 
        return NULL;
    }

    unsigned char header[4];
    if (fread(header, 1, 4, f) != 4) {
        printf("Error: Failed to read file header.\n");
        fclose(f); free(file); return NULL;
    }

    file->data_type = header[2];
    int num_dimensions = header[3];
    file->dim=header[3];
    file->dim_array = (int*)calloc(num_dimensions, sizeof(int));
    if (file->dim_array == NULL) {
        printf("Memory allocation failed for dimensions.\n");
        fclose(f); free(file); return NULL;
    }
    file->count = 1;
    for (int k = 0; k < num_dimensions; ++k) {
        unsigned char dim_bytes[4];
        if (fread(dim_bytes, 1, 4, f) != 4) {
            printf("Error: Failed to read dimensions.\n");
            goto error_cleanup;
        }
        int dim_val = ((int)dim_bytes[0] << 24) | ((int)dim_bytes[1] << 16) | 
                      ((int)dim_bytes[2] << 8)  | (int)dim_bytes[3];
        file->dim_array[k] = dim_val;
        file->count *= dim_val;
    }

    int total = file->count;
    int bytes_per_elem = 0;
    if (file->data_type == 8 || file->data_type == 9) bytes_per_elem = 1;    
    else if (file->data_type == 11) bytes_per_elem = 2;                        // Short
    else if (file->data_type == 12 || file->data_type == 13) bytes_per_elem = 4; // Int, Float
    else if (file->data_type == 14) bytes_per_elem = 8;                        // Double
    else {
        printf("Invalid data type: %d\n", file->data_type);
        goto error_cleanup;
    }

    file->array = malloc(bytes_per_elem * total);
    if (file->array == NULL) {
        printf("Memory allocation failed for data array.\n");
        goto error_cleanup;
    }

    // Fast block read everything at once
    size_t elements_read = fread(file->array, bytes_per_elem, total, f);
    if (elements_read != (size_t)total) {
        printf("Warning: Expected %d elements, but only read %zu.\n", total, elements_read);
    }

    if (bytes_per_elem > 1) {
        unsigned char *raw_ptr = (unsigned char *)(file->array);
        for (int i = 0; i < total; ++i) {
            reverse_bytes(raw_ptr + (i * bytes_per_elem), bytes_per_elem);
        }
    }
	printf("Header bytes: %02X %02X %02X %02X\n", header[0], header[1], header[2], header[3]);
    fclose(f);
    return file;

error_cleanup:
    if (file->dim_array) free(file->dim_array);
    if (file->array) free(file->array);
    fclose(f);
    free(file);
    return NULL;
}

