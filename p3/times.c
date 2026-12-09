/**
 *
 * Descripcion: Implementation of time measurement functions
 *
 * Fichero: times.c
 * Autor: Carlos Aguirre Maeso
 * Version: 1.0
 * Fecha: 16-09-2019
 *
 */

#include "times.h"
#include "search.h"
#include "gen.h"
#include "permutations.h"
#include <limits.h>
#include <stdint.h>

/**
 * Measures search performance across a range of dictionary sizes and writes
 * one result row per size to file.
 *
 * @param method Search algorithm to measure.
 * @param order SORTED or NOT_SORTED dictionary order.
 * @param file Output path for the measurement table.
 * @param min_size First dictionary size to measure.
 * @param max_size Maximum dictionary size to measure.
 * @param size_incr Increment between dictionary sizes.
 * @param n_perms Number of dictionary permutations to average over.
 * @param generator Generates search keys in [1, dictionary size].
 * @param n_keys Number of generated queries per dictionary entry.
 * @return OK on success; ERR if arguments, allocation, measurement, or writing
 *         fails.
 */
short average_search_time(pfunc_search method, char order, int size, int n_perms, pfunc_key_generator generator, int n_keys, PTIME_AA ptime) {
    PDICT pdict = NULL;
    int **perms = NULL;
    int *keys = NULL;
    int i, j, pos, ob;
    long long total_ob = 0;
    long long total_searches;
    int min_ob = -1, max_ob = 0;
    clock_t start, end;

    if (!method || !generator || !ptime || size <= 0 || n_perms <= 0 ||
        n_keys <= 0 || (order != SORTED && order != NOT_SORTED) ||
        (method == bin_search && order != SORTED) ||
        (method == lin_auto_search && order != NOT_SORTED) ||
        (long long)n_perms * n_keys > INT_MAX ||
        (size_t)n_keys > SIZE_MAX / sizeof(*keys)) {
        return ERR;
    }

    pdict = init_dictionary(size, order);
    if (!pdict) return ERR;

    perms = generate_permutations(n_perms, size);
    if (!perms) {
        free_dictionary(pdict);
        return ERR;
    }

    keys = (int *)malloc(sizeof(*keys) * (size_t)n_keys);
    if (!keys) {
        for (i = 0; i < n_perms; i++) free(perms[i]);
        free(perms);
        free_dictionary(pdict);
        return ERR;
    }

    generator(keys, n_keys, size);
    ptime->time = 0.0;

    for (i = 0; i < n_perms; i++) {
        pdict->n_data = 0;
        if (massive_insertion_dictionary(pdict, perms[i], size) == ERR) {
            free(keys);
            for (j = 0; j < n_perms; j++) free(perms[j]);
            free(perms);
            free_dictionary(pdict);
            return ERR;
        }

        start = clock();
        if (start == (clock_t)-1) {
            free(keys);
            for (j = 0; j < n_perms; j++) free(perms[j]);
            free(perms);
            free_dictionary(pdict);
            return ERR;
        }
        for (j = 0; j < n_keys; j++) {
            ob = search_dictionary(pdict, keys[j], &pos, method);
            if (ob == ERR || pos == NOT_FOUND) {
                free(keys);
                for (int k = 0; k < n_perms; k++) free(perms[k]);
                free(perms);
                free_dictionary(pdict);
                return ERR;
            }

            total_ob += ob;
            if (min_ob == -1 || ob < min_ob) min_ob = ob;
            if (ob > max_ob) max_ob = ob;
        }
        end = clock();
        if (end == (clock_t)-1 || start == (clock_t)-1) {
            free(keys);
            for (j = 0; j < n_perms; j++) free(perms[j]);
            free(perms);
            free_dictionary(pdict);
            return ERR;
        }
        
        ptime->time += (double)(end - start) / CLOCKS_PER_SEC;
    }
    total_searches = (long long)n_perms * n_keys;
    ptime->size = size;
    ptime->n_elems = total_searches;
    ptime->time /= (double)total_searches;
    ptime->average_ob = (double)total_ob / total_searches;
    ptime->min_ob = min_ob;
    ptime->max_ob = max_ob;

    free(keys);
    for (i = 0; i < n_perms; i++) {
        free(perms[i]);
    }
    free(perms);
    free_dictionary(pdict);

    return OK;
}

/**
 * Measures searches in one randomly permuted dictionary.
 *
 * @param method Search algorithm to measure.
 * @param order SORTED or NOT_SORTED dictionary order.
 * @param size Number of dictionary entries.
 * @param n_perms Number of dictionary permutations to average over.
 * @param generator Generates search keys in [1, size].
 * @param n_keys Number of generated queries per dictionary entry.
 * @param ptime Receives dictionary size, search count, elapsed time, and
 *              minimum, maximum, and average basic-operation counts.
 * @return OK on success; ERR if arguments, allocation, measurement, or timing
 *         fails.
 */
short generate_search_times(pfunc_search method, char order, char* file, int min_size, int max_size, int size_incr, int n_perms, pfunc_key_generator generator, int n_keys) {
  int i, n_times, size;
  PTIME_AA ptime = NULL;

  if (!method || !file || !generator || min_size <= 0 || max_size < min_size ||
      size_incr <= 0 || n_perms <= 0 || n_keys <= 0) {
    return ERR;
  }

  if (order != SORTED && order != NOT_SORTED) return ERR;
  n_times = ((max_size - min_size) / size_incr) + 1;

  ptime = (PTIME_AA)malloc(sizeof(TIME_AA) * n_times);
  if (ptime == NULL) {
    return ERR;
  }

  for (i = 0, size = min_size; i < n_times; i++) {
    if (average_search_time(method, order, size, n_perms, generator, n_keys, &ptime[i]) == ERR) {
      free(ptime);
      return ERR;
    }
    if (i + 1 < n_times) size += size_incr;
  }

  if (save_time_table(file, ptime, n_times) == ERR) {
    free(ptime);
    return ERR;
  }

  free(ptime);
  return OK;
}


/**
 * Writes measurement records as five whitespace-separated columns:
 * dictionary size, elapsed seconds, average operations, maximum operations,
 * and minimum operations.
 *
 * @param file Output path.
 * @param times Array of measurement records.
 * @param n_times Number of records in times.
 * @return OK on success; ERR if arguments or file operations fail.
 */
short save_time_table(char *file, PTIME_AA times, int n_times) {
  int i;
  FILE *fp = NULL;

  if (!file || !times || n_times <= 0) {
    return ERR;
  }

  fp = fopen(file, "w");
  if (fp == NULL) {
    return ERR;
  }

  for (i = 0; i < n_times; i++) {
    if (fprintf(fp, "%d %.12f %f %d %d\n",
                times[i].size,
                times[i].time,
                times[i].average_ob,
                times[i].max_ob,
                times[i].min_ob) < 0) {
      fclose(fp);
      return ERR;
    }
  }

  if (fclose(fp) != 0) {
    return ERR;
  }

  return OK;
}
