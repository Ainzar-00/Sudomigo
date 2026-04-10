package com.example.Sudomigo.sudoku

import org.springframework.http.ResponseEntity
import org.springframework.web.bind.annotation.*

@RestController
@RequestMapping("/api/sudoku")
class SudokuController(private val service: SudokuGeneratorService) {

    /**
     * GET /api/sudoku/generate
     * Generate a puzzle with default options.
     *
     * Response:
     * {
     *   "puzzle": "123....",
     *   "num_clues": 28,
     *   "geo_mean_guesses": 1.5,
     *   "loss": 27.3
     * }
     */
    @GetMapping("/generate")
    fun generate(): ResponseEntity<SudokuPuzzle> {
        val puzzle = service.generate()
        return ResponseEntity.ok(puzzle)
    }

    /**
     * POST /api/sudoku/generate
     * Generate a puzzle with custom options.
     *
     * Request body (all fields optional, defaults shown):
     * {
     *   "clueWeight":   1.0,
     *   "guessWeight":  0.5,
     *   "randomWeight": 1.0,
     *   "cluesToDrop":  3,
     *   "numEvals":     10,
     *   "poolSize":     500,
     *   "pencilmark":   true
     * }
     */
    @PostMapping("/generate")
    fun generateWithOptions(@RequestBody options: GeneratorOptions): ResponseEntity<SudokuPuzzle> {
        val puzzle = service.generate(options)
        return ResponseEntity.ok(puzzle)
    }
}