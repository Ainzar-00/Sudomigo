package com.example.Sudomigo.sudoku

import java.io.File

internal object SudokuGeneratorNative {

    init {
        val libStream = SudokuGeneratorNative::class.java
            .getResourceAsStream("/native/libsudoku_generator.so")
            ?: error("Native library not found in resources")

        val tempFile = File.createTempFile("libsudoku_generator", ".so")
        tempFile.deleteOnExit()
        libStream.use { input -> tempFile.outputStream().use { input.copyTo(it) } }
        System.load(tempFile.absolutePath)
    }

    external fun createDefault(): Long
    external fun createWithOptions(
        clueWeight: Double, guessWeight: Double, randomWeight: Double,
        cluesToDrop: Int, numEvals: Int, poolSize: Int, pencilmark: Int
    ): Long
    external fun destroy(handle: Long)
    external fun generatePuzzle(handle: Long): String?
}