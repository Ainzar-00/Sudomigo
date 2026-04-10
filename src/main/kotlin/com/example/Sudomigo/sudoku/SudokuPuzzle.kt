package com.example.Sudomigo.sudoku


import com.fasterxml.jackson.annotation.JsonProperty

data class SudokuPuzzle(
    @JsonProperty("puzzle")
    val puzzle: String,

    @JsonProperty("num_clues")
    val numClues: Int,

    @JsonProperty("geo_mean_guesses")
    val geoMeanGuesses: Double,

    @JsonProperty("loss")
    val loss: Double
)