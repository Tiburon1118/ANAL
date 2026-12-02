#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gen.h"
#include "search.h"

PDICT init_dictionary(int size, char order){

    if(size <= 0 || (order != NOT_SORTED && order != SORTED)){
        return NULL;
    }

    PDICT dic = NULL;

    if(!(dic = (PDICT)malloc(sizeof(DICT)))){
        return NULL;
    }

    dic->size = size;
    dic->n_data = 0;
    dic->order = order;

    if(!(dic->table = (int*)malloc(size * sizeof(int)))){
        free(dic);
        return NULL;
    }

    return dic;
}

void free_dictionary(PDICT pdict){

    if(!pdict){
        return;
    }else{
        free(pdict->table);
        free(pdict);
    }

    return;
}

int insert_dictionary(PDICT dict, int key){

    if(!dict|| dict->n_data >= dict->size){
        return ERR;
    }

    int j = dict->n_data - 1;

    if(dict->order == NOT_SORTED){
        dict->table[dict->n_data] = key;
        dict->n_data++;
    }else{

        while (j >= 0 && dict->table[j] > key){
            dict->table[j + 1] = dict->table[j];
            j--;
        }  
        dict->table[j + 1] = key;
        dict->n_data++;
        }

    return OK;
}


int massive_insertion_dictionary(PDICT pdict, int* keys, int n_keys){


    if(!pdict || !keys || n_keys <= 0 || (pdict->n_data + n_keys) > pdict->size){
        return ERR;
    }

    int i;

    for(i=0; i< n_keys; i++){

        if(insert_dictionary(pdict,keys[i]) == ERR){
            return ERR;
        }

    }

    return OK;

}

/**
 * Searches for a key in the dictionary using a caller-provided search method.
 *
 * @param pdict Dictionary to search.
 * @param key Key to locate.
 * @param ppos Output pointer receiving the index of the found key or NOT_FOUND.
 * @param method Function implementing the search strategy.
 * @return Number of operations performed by the search or ERR on invalid input.
 */
int search_dictionary(PDICT pdict, int key, int *ppos, pfunc_search method) {
    if (!pdict || !pdict->table || !ppos || !method) {
        return ERR;
    }

    if (pdict->n_data == 0) {
        *ppos = NOT_FOUND;
        return 0;
    }

    return method(pdict->table, 0, pdict->n_data - 1, key, ppos);
}

/**
 * Performs a binary search in a sorted table.
 *
 * @param table Array to search.
 * @param F Lower-bound index of the search interval.
 * @param L Upper-bound index of the search interval.
 * @param key Key being searched.
 * @param ppos Output pointer receiving the key position or NOT_FOUND.
 * @return Number of comparisons performed.
 */
int bin_search(int *table, int F, int L, int key, int *ppos) {
    int m, cdc = 0;

    if (!table || !ppos || F < 0 || F > L) {
        return ERR;
    }

    while (F <= L) {
        m = F + (L - F) / 2;
        cdc++;

        if (table[m] == key) {
            *ppos = m;
            return cdc;
        } else if (key < table[m]) {
            L = m - 1;
        } else {
            F = m + 1;
        }
    }

    *ppos = NOT_FOUND;
    return cdc;
}

/**
 * Performs a linear search in a table interval.
 *
 * @param table Array to search.
 * @param F Lower-bound index of the search interval.
 * @param L Upper-bound index of the search interval.
 * @param key Key being searched.
 * @param ppos Output pointer receiving the key position or NOT_FOUND.
 * @return Number of comparisons performed.
 */
int lin_search(int *table, int F, int L, int key, int *ppos) {
    int i, cdc = 0;

    if (!table || !ppos || F < 0 || F > L) {
        return ERR;
    }

    for (i = F; i <= L; i++) {
        cdc++;
        if (table[i] == key) {
            *ppos = i;
            return cdc;
        }
    }

    *ppos = NOT_FOUND;
    return cdc;
}

/**
 * Performs a linear search that moves a found key one position closer to the front.
 *
 * @param table Array to search.
 * @param F Lower-bound index of the search interval.
 * @param L Upper-bound index of the search interval.
 * @param key Key being searched.
 * @param ppos Output pointer receiving the final key position or NOT_FOUND.
 * @return Number of comparisons performed.
 */
int lin_auto_search(int *table, int F, int L, int key, int *ppos) {
    int i, aux, cdc = 0;

    if (!table || !ppos || F < 0 || F > L) {
        return ERR;
    }

    for (i = F; i <= L; i++) {
        cdc++;
        if (table[i] == key) {
            if (i > F) {
                aux = table[i];
                table[i] = table[i - 1];
                table[i - 1] = aux;
                *ppos = i - 1;
            } else {
                *ppos = F;
            }
            return cdc;
        }
    }

    *ppos = NOT_FOUND;
    return cdc;
}


static double uniform_rand(void) {
    return (double)rand() / ((double)RAND_MAX + 1.0);
}

void uniform_key_generator(int* keys, int n_keys, int max) {
    if (!keys || n_keys <= 0 || max <= 0) return;

    for (int i = 0; i < n_keys; i++) {
        keys[i] = (int)(uniform_rand() * max);
    }
}


void potential_key_generator(int* keys, int n_keys, int max) {
    if (!keys || n_keys <= 0 || max <= 0) return;


    double exponent = 2.0; 

    for (int i = 0; i < n_keys; i++) {
        double u = uniform_rand();
        /* Al elevar u in [0,1) a una potencia > 1, los valores se acercan a 0 */
        keys[i] = (int)(pow(u, exponent) * max);
    }
}


void gaussian_key_generator(int* keys, int n_keys, int max) {
    if (!keys || n_keys <= 0 || max <= 0) return;

    double mean = max / 2.0;
    double std_dev = max / 6.0;

    for (int i = 0; i < n_keys; i++) {
        double sum = 0.0;

        for (int j = 0; j < 12; j++) {
            sum += uniform_rand();
        }
        double z = sum - 6.0;
        int val = (int)(mean + z * std_dev);

        if (val < 0) val = 0;
        if (val >= max) val = max - 1;

        keys[i] = val;
    }
}
