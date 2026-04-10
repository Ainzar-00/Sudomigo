#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Opaque handle to a Generator instance.
 */
typedef void* GeneratorHandle;

/**
 * Result returned from generate_puzzle().
 * JSON string is heap-allocated; call free_result() when done.
 */
typedef struct {
    char* json;    // e.g. {"puzzle":"...","num_clues":28,"geo_mean_guesses":1.0,"loss":42.3}
    int   error;   // 0 = success, non-zero = failure
} GeneratorResult;

/**
 * Create a Generator with default options.
 * Returns NULL on failure.
 */
GeneratorHandle sudoku_generator_create();

/**
 * Create a Generator with custom options.
 *
 * @param clue_weight     scoring weight for number of clues       (default 1.0)
 * @param guess_weight    scoring weight (exponent) for guesses    (default 0.5)
 * @param random_weight   scoring weight for uniform noise         (default 1.0)
 * @param clues_to_drop   clues dropped before re-completing       (default 3)
 * @param num_evals       permutations evaluated per puzzle        (default 10)
 * @param pool_size       number of top-scored puzzles in pool     (default 500)
 * @param pencilmark      1 = pencilmark mode, 0 = vanilla         (default 1)
 */
GeneratorHandle sudoku_generator_create_with_options(
    double clue_weight,
    double guess_weight,
    double random_weight,
    int    clues_to_drop,
    int    num_evals,
    int    pool_size,
    int    pencilmark
);

/**
 * Destroy a Generator and free its memory.
 */
void sudoku_generator_destroy(GeneratorHandle handle);

/**
 * Generate a single puzzle.
 * The returned GeneratorResult.json must be freed with sudoku_free_result().
 */
GeneratorResult sudoku_generate_puzzle(GeneratorHandle handle);

/**
 * Free the JSON string inside a GeneratorResult.
 */
void sudoku_free_result(GeneratorResult result);

#ifdef __cplusplus
}
#endif