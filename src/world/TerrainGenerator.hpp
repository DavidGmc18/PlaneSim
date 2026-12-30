#pragma once

#include <FastNoiseLite/FastNoiseLite.h>

class TerrainGenerator {
    FastNoiseLite noise;

public:
    TerrainGenerator(int seed);
    float getHeight(float x, float z) const;
};