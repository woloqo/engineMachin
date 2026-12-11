#ifndef WORLD_H
#define WORLD_H

#include <unordered_map>
#include <memory>
#include <climits>
#include <cmath>
#include <queue>
#include <glm/glm.hpp>
#include "Chunk.h"
#include "Block.h"
#include "FastNoise.h"

const int WORLD_SIZE = 3;
const int CHUNK_LOAD_PER_FRAME = 4;
const int RENDER_DISTANCE = 8;

struct IVec2Hash{
    size_t operator()(const glm::ivec2& v) const {
        return (size_t)(v.x * 73856093) ^ (size_t)(v.y * 19349663);
    }
};

class World{
public:
    BlockType getBlock(int wx, int wy, int wz) const;
    void setBlock(int wx, int wy, int wz, BlockType t);

    void update(const glm::vec3& playerPos);
    void render();

    glm::ivec2 worldToChunk(const glm::vec3& position);
    void markNeighborsDirty(glm::ivec2 c);

    void unloadChunk(glm::ivec2 c);
    void loadChunk(glm::ivec2 c);

    World();

    void generateWorld();

private:
    std::unordered_map<glm::ivec2, std::unique_ptr<Chunk>, IVec2Hash> chunks;
    FastNoise noiseMap;

    Chunk* getChunk(glm::ivec2 c) const;
    void markDirty(glm::ivec2 c);

    glm::ivec2 lastPlayerChunkPos = {0, 0};
    bool initialized = false;

    std::deque<glm::ivec2> loadQueue;
    std::deque<glm::ivec2> unloadQueue;
    std::deque<glm::ivec2> meshQueue;
};

#endif