#include "TerrainGenerator.hpp"
#include <glm/glm.hpp>

TerrainGenerator::TerrainGenerator(int seed) {
    this->noise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    this->noise.SetFractalType(FastNoiseLite::FractalType_Ridged);
    this->noise.SetSeed(seed + 42);
    this->noise.SetFractalOctaves(4);
}

const float RNW_WIDTH = 32.0f;
const float RNW_LENGTH = 2400.0f;
const float RNW_RADIUS = 64.0f;

const float VALLEY_RADIUS = 1500.0f;

float TerrainGenerator::getHeight(float x, float z) const {
    if (x >= -(RNW_WIDTH/2) && x <= (RNW_WIDTH/2) && z >= -(RNW_LENGTH/2) && z <= (RNW_LENGTH/2)) {
        return 0.0f;
    }

    float distance_runway = glm::distance(glm::vec2(x, z), glm::vec2(0.0f, glm::clamp(z, -(RNW_LENGTH/2), (RNW_LENGTH/2))));

    float a = std::min(distance_runway / 2.0f, 1000.0f);
    float height = a * this->noise.GetNoise(0.02f * x, 0.02f * z) - 10.0f;

    return height;
}