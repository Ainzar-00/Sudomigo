#include "sudoku_generator.h"
#include <jni.h>
#include <cstring>

// ─────────────────────────────────────────────────────────────────────────────
// JNI method signatures must match the Kotlin class:
//   package com.yourapp.sudoku
//   object SudokuGeneratorNative
// ─────────────────────────────────────────────────────────────────────────────

extern "C" {

// Create a generator with default options. Returns a native pointer as jlong.
JNIEXPORT jlong JNICALL
Java_com_yourapp_sudoku_SudokuGeneratorNative_createDefault(JNIEnv*, jobject) {
    return reinterpret_cast<jlong>(sudoku_generator_create());
}

// Create a generator with custom options.
JNIEXPORT jlong JNICALL
Java_com_yourapp_sudoku_SudokuGeneratorNative_createWithOptions(
    JNIEnv*, jobject,
    jdouble clue_weight,
    jdouble guess_weight,
    jdouble random_weight,
    jint    clues_to_drop,
    jint    num_evals,
    jint    pool_size,
    jint    pencilmark)
{
    return reinterpret_cast<jlong>(
        sudoku_generator_create_with_options(
            clue_weight, guess_weight, random_weight,
            clues_to_drop, num_evals, pool_size, pencilmark));
}

// Destroy a generator and free its memory.
JNIEXPORT void JNICALL
Java_com_yourapp_sudoku_SudokuGeneratorNative_destroy(JNIEnv*, jobject, jlong handle) {
    sudoku_generator_destroy(reinterpret_cast<GeneratorHandle>(handle));
}

// Generate a single puzzle. Returns a JSON string, or null on failure.
JNIEXPORT jstring JNICALL
Java_com_yourapp_sudoku_SudokuGeneratorNative_generatePuzzle(JNIEnv* env, jobject, jlong handle) {
    GeneratorResult result = sudoku_generate_puzzle(reinterpret_cast<GeneratorHandle>(handle));

    jstring json = nullptr;
    if (result.error == 0 && result.json != nullptr) {
        json = env->NewStringUTF(result.json);
    }
    sudoku_free_result(result);
    return json;
}

} // extern "C"