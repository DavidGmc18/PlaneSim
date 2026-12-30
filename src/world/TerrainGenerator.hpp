#pragma once

#include <FastNoiseLite/FastNoiseLite.h>

class TerrainGenerator {
    FastNoiseLite n1;

public:
    TerrainGenerator(int seed);
    float getHeight(float x, float z) const;
};