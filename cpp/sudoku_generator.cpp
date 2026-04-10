#include "sudoku_generator.h"
#include "../include/tdoku.h"
#include "util.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

using namespace std;

// ─────────────────────────────────────────────
// Internal Generator (extracted from generate.cc)
// ─────────────────────────────────────────────

struct GeneratorOptions {
    double clue_weight    = 1.0;
    double guess_weight   = 0.5;
    double random_weight  = 1.0;
    int    clues_to_drop  = 3;
    int    num_evals      = 10;
    int    pool_size      = 500;
    bool   pencilmark     = true;
    bool   minimize       = true;
};

struct Generator {
    GeneratorOptions opts_;
    Util util_{};
    vector<pair<double, string>> pool_;
    set<string> pool_set_;

    static constexpr const char* kInitPencilmark =
        "123456789123456789123456789123456789123456789123456789123456789123456789123456789"
        "123456789123456789123456789123456789123456789123456789123456789123456789123456789"
        "123456789123456789123456789123456789123456789123456789123456789123456789123456789"
        "123456789123456789123456789123456789123456789123456789123456789123456789123456789"
        "123456789123456789123456789123456789123456789123456789123456789123456789123456789"
        "123456789123456789123456789123456789123456789123456789123456789123456789123456789"
        "123456789123456789123456789123456789123456789123456789123456789123456789123456789"
        "123456789123456789123456789123456789123456789123456789123456789123456789123456789"
        "123456789123456789123456789123456789123456789123456789123456789123456789123456789";

    static constexpr const char* kInitVanilla =
        ".................................................................................";

    explicit Generator(const GeneratorOptions& opts) : opts_(opts) {
        initPool();
    }

    void initPool() {
        double loss = numeric_limits<double>::max();
        const string& initial = opts_.pencilmark ? kInitPencilmark : kInitVanilla;
        for (int i = 0; i < opts_.pool_size; i++) {
            pool_.emplace_back(make_pair(loss, initial));
        }
        make_heap(pool_.begin(), pool_.end());
    }

    bool hasUniqueSolution(const char* puzzle) {
        char solution[81];
        size_t guesses = 0;
        return TdokuSolverDpllTriadSimd(puzzle, 2, 0, solution, &guesses) == 1;
    }

    double meanLogGuesses(char* puzzle) {
        char solution[81];
        double sum = 0.0;
        for (int j = 0; j < opts_.num_evals; j++) {
            util_.PermuteSudoku(puzzle, opts_.pencilmark);
            size_t guesses = 0;
            TdokuSolverDpllTriadSimd(puzzle, 1, 0, solution, &guesses);
            sum += log((double)guesses + 1);
        }
        return opts_.num_evals == 0 ? 0.0 : sum / opts_.num_evals;
    }

    int numClues(const char* puzzle) {
        int count = 0;
        if (opts_.pencilmark) {
            for (int i = 0; i < 729; i++) if (puzzle[i] == '.') count++;
        } else {
            for (int i = 0; i < 81;  i++) if (puzzle[i] != '.') count++;
        }
        return count;
    }

    tuple<int, double, double> evaluate(const char* puzzle) {
        char buf[729];
        strncpy(buf, puzzle, 729);

        int    clues           = numClues(buf);
        double mean_log_guess  = meanLogGuesses(buf);
        double loss;

        if (hasUniqueSolution(buf)) {
            loss = clues * opts_.clue_weight
                 - exp(mean_log_guess * opts_.guess_weight)
                 + util_.RandomDouble() * opts_.random_weight;
        } else {
            loss = numeric_limits<double>::max();
        }
        return make_tuple(clues, exp(mean_log_guess), loss);
    }

    // Generate one puzzle and return it as a JSON string.
    // Returns empty string on failure.
    string generateOne() {
        size_t size = opts_.pencilmark ? 729 : 81;
        char puzzle[729];

        // Retry loop — some attempts will be skipped (duplicates, no unique solution, etc.)
        for (int attempt = 0; attempt < 10000; attempt++) {
            size_t which = util_.RandomUInt() % pool_.size();
            string& pattern = pool_[which].second;
            memcpy(puzzle, pattern.c_str(), size);
            if (size == 81) puzzle[81] = '\0';

            // Drop clues to unconstrain
            int dropped = 0;
            for (int j : util_.Permutation(size)) {
                if (dropped == opts_.clues_to_drop) break;
                if (opts_.pencilmark) {
                    if (puzzle[j] == '.') {
                        puzzle[j] = (char)('1' + (j % 9));
                        dropped++;
                    }
                } else {
                    if (puzzle[j] != '.') {
                        puzzle[j] = '.';
                        dropped++;
                    }
                }
            }

            // Re-complete and optionally minimize
            if (opts_.clues_to_drop > 0) {
                if (!TdokuConstrain(opts_.pencilmark, puzzle)) continue;
                if (opts_.minimize) {
                    TdokuMinimize(opts_.pencilmark, false, puzzle);
                }
            }

            auto [num_clues, geo_mean_guesses, loss] = evaluate(puzzle);

            // Skip duplicates
            string puzzle_str(puzzle, size);
            if (puzzle_str == pattern) continue;
            if (pool_set_.count(puzzle_str)) continue;

            // Skip if worse than everything in the pool
            if (loss > pool_.front().first) continue;

            // Add to pool, evict worst
            pool_set_.insert(puzzle_str);
            pool_.emplace_back(make_pair(loss, puzzle_str));
            push_heap(pool_.begin(), pool_.end());
            pop_heap(pool_.begin(), pool_.end());
            if (pool_set_.count(pool_.back().second)) {
                pool_set_.erase(pool_.back().second);
            }
            pool_.pop_back();

            // Build JSON
            // Escape puzzle string (it's ASCII digits/dots, safe to embed directly)
            ostringstream json;
            json << "{"
                 << "\"puzzle\":\""      << puzzle_str        << "\","
                 << "\"num_clues\":"     << num_clues          << ","
                 << "\"geo_mean_guesses\":" << geo_mean_guesses << ","
                 << "\"loss\":"          << loss
                 << "}";
            return json.str();
        }
        return ""; // failed after max attempts
    }
};

// ─────────────────────────────────────────────
// C API implementation
// ─────────────────────────────────────────────

GeneratorHandle sudoku_generator_create() {
    GeneratorOptions opts{};
    return static_cast<GeneratorHandle>(new Generator(opts));
}

GeneratorHandle sudoku_generator_create_with_options(
    double clue_weight,
    double guess_weight,
    double random_weight,
    int    clues_to_drop,
    int    num_evals,
    int    pool_size,
    int    pencilmark)
{
    GeneratorOptions opts;
    opts.clue_weight   = clue_weight;
    opts.guess_weight  = guess_weight;
    opts.random_weight = random_weight;
    opts.clues_to_drop = clues_to_drop;
    opts.num_evals     = num_evals;
    opts.pool_size     = pool_size;
    opts.pencilmark    = (pencilmark != 0);
    return static_cast<GeneratorHandle>(new Generator(opts));
}

void sudoku_generator_destroy(GeneratorHandle handle) {
    delete static_cast<Generator*>(handle);
}

GeneratorResult sudoku_generate_puzzle(GeneratorHandle handle) {
    auto* gen = static_cast<Generator*>(handle);
    string result = gen->generateOne();

    GeneratorResult r{};
    if (result.empty()) {
        r.error = 1;
        r.json  = nullptr;
    } else {
        r.error = 0;
        r.json  = strdup(result.c_str()); // caller must free via sudoku_free_result
    }
    return r;
}

void sudoku_free_result(GeneratorResult result) {
    free(result.json);
}