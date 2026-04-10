package com.example.Sudomigo.sudoku

import com.fasterxml.jackson.module.kotlin.jacksonObjectMapper
import com.fasterxml.jackson.module.kotlin.readValue
import jakarta.annotation.PreDestroy
import org.springframework.stereotype.Service

@Service
class SudokuGeneratorService {

    private val mapper = jacksonObjectMapper()
    private val handle: Long = SudokuGeneratorNative.createDefault()

    fun generate(): SudokuPuzzle {
        val json = SudokuGeneratorNative.generatePuzzle(handle)
            ?: error("Native generator failed")
        return mapper.readValue(json)
    }

    fun generate(options: GeneratorOptions): SudokuPuzzle {
        val tempHandle = SudokuGeneratorNative.createWithOptions(
            options.clueWeight, options.guessWeight, options.randomWeight,
            options.cluesToDrop, options.numEvals, options.poolSize,
            if (options.pencilmark) 1 else 0
        )
        return try {
            val json = SudokuGeneratorNative.generatePuzzle(tempHandle)
                ?: error("Native generator failed")
            mapper.readValue(json)
        } finally {
            SudokuGeneratorNative.destroy(tempHandle)
        }
    }

    @PreDestroy
    fun cleanup() {
        SudokuGeneratorNative.destroy(handle)
    }
}

data class GeneratorOptions(
    val clueWeight:   Double  = 1.0,
    val guessWeight:  Double  = 0.5,
    val randomWeight: Double  = 1.0,
    val cluesToDrop:  Int     = 3,
    val numEvals:     Int     = 10,
    val poolSize:     Int     = 500,
    val pencilmark:   Boolean = true
)