#include "../include/World.h"

static int floorDiv(int a, int b){   // b > 0
    int q = a / b;
    if((a % b != 0) && (a < 0)) --q;
    return q;
}

glm::ivec2 World::worldToChunk(const glm::vec3& position){
    return glm::ivec2(std::floor(position.x / CHUNK_SIZE), std::floor(position.z / CHUNK_SIZE));
}

World::World(){
    //noise for map generator
    noiseMap.SetSeed(1337);
    noiseMap.SetNoiseType(FastNoise::SimplexFractal);
    noiseMap.SetFrequency(0.008f);
    noiseMap.SetFractalOctaves(5);
    noiseMap.SetFractalLacunarity(2.0f);
    noiseMap.SetFractalGain(0.5f);

    /*
    for(int x = 0; x < n; x++)
        for(int z = 0; z < n; z++){
            glm::ivec2 c(x, z);
            chunks[c] = std::make_unique<Chunk>(c);
            chunks[c]->generate(noiseMap);
        }
    update();
    */
    for(int x = lastPlayerChunkPos.x - RENDER_DISTANCE; x <= lastPlayerChunkPos.x + RENDER_DISTANCE; x++)
        for(int z = lastPlayerChunkPos.y - RENDER_DISTANCE; z <= lastPlayerChunkPos.y + RENDER_DISTANCE; z++)
            loadChunk({x, z});
}

void World::generateWorld(){
    FastNoise noise(1337); //default seed
}

Chunk* World::getChunk(glm::ivec2 c) const {
    auto it = chunks.find(c);
    return it == chunks.end() ? nullptr : it->second.get();
}

void World::markDirty(glm::ivec2 c){
    if(Chunk* ch = getChunk(c)) ch->dirty = true;
}

void World::markNeighborsDirty(glm::ivec2 c) {
    markDirty({c.x + 1, c.y});
    markDirty({c.x - 1, c.y});
    markDirty({c.x, c.y + 1});
    markDirty({c.x, c.y - 1});
}

BlockType World::getBlock(int wx, int wy, int wz) const {
    if(wy < 0) return STONE;              // suelo sólido: no dibujar cara inferior
    if(wy >= CHUNK_HEIGHT) return AIR;

    glm::ivec2 c(floorDiv(wx, CHUNK_SIZE), floorDiv(wz, CHUNK_SIZE));
    Chunk* ch = getChunk(c);
    if(!ch) return STONE;                 // fuera del mundo: sólido (sin caras al vacío)

    return ch->getBlock(wx - c.x * CHUNK_SIZE, wy, wz - c.y * CHUNK_SIZE);
}

void World::setBlock(int wx, int wy, int wz, BlockType t){
    if(wy < 0 || wy >= CHUNK_HEIGHT) return;

    glm::ivec2 c(floorDiv(wx, CHUNK_SIZE), floorDiv(wz, CHUNK_SIZE));
    Chunk* ch = getChunk(c);
    if(!ch) return;

    int lx = wx - c.x * CHUNK_SIZE;
    int lz = wz - c.y * CHUNK_SIZE;
    ch->setBlock(lx, wy, lz, t);
    ch->dirty = true;

    if(lx == 0)              markDirty({c.x - 1, c.y});
    if(lx == CHUNK_SIZE - 1) markDirty({c.x + 1, c.y});
    if(lz == 0)              markDirty({c.x, c.y - 1});
    if(lz == CHUNK_SIZE - 1) markDirty({c.x, c.y + 1});
}

void World::unloadChunk(glm::ivec2 c) {
    if(chunks.erase(c) > 0) markNeighborsDirty(c);
}

void World::loadChunk(glm::ivec2 c) {
    if(getChunk(c)) return;

    auto chunk = std::make_unique<Chunk>(c);

    chunk->generate(noiseMap);
    chunk->dirty = true;

    chunks.emplace(c, std::move(chunk));

    markNeighborsDirty(c);
}

/*void World::update(const glm::vec3& cameraPos){
    glm::vec2 pos = worldToChunk(cameraPos);
    int done = 0;
    for(auto& [coord, ch] : chunks){
        if(!ch->dirty) continue;
        ch->updateMesh(*this);
        if(++done >= CHUNK_LOAD_PER_FRAME) break;
    }
}
*/

void World::update(const glm::vec3& cameraPos){
    glm::ivec2 actualPos = worldToChunk(cameraPos);

    if(actualPos != lastPlayerChunkPos){
        //region anterior
        int oldMinX = lastPlayerChunkPos.x - RENDER_DISTANCE;
        int oldMaxX = lastPlayerChunkPos.x + RENDER_DISTANCE;
        int oldMinZ = lastPlayerChunkPos.y - RENDER_DISTANCE;
        int oldMaxZ = lastPlayerChunkPos.y + RENDER_DISTANCE;
        //region actual
        int newMinX = actualPos.x - RENDER_DISTANCE;
        int newMaxX = actualPos.x + RENDER_DISTANCE;
        int newMinZ = actualPos.y - RENDER_DISTANCE;
        int newMaxZ = actualPos.y + RENDER_DISTANCE;
        //interseccion
        int minX = std::max(oldMinX, newMinX);
        int maxX = std::min(oldMaxX, newMaxX);
        int minZ = std::max(oldMinZ, newMinZ);
        int maxZ = std::min(oldMaxZ, newMaxZ);

        //si no hay interseccion
        if(minX > maxX || minZ > maxZ){
            for(int x = oldMinX; x <= oldMaxX; x++) for(int z = oldMinZ; z <= oldMaxZ; z++) unloadChunk({x, z});
            for(int x = newMinX; x <= newMaxX; x++) for(int z = newMinZ; z <= newMaxZ; z++) loadChunk({x, z});
        }
        else{
            //descargar chunks
            //norte
            for(int z = oldMinZ; z < minZ; z++) for(int x = oldMinX; x <= oldMaxX; x++) unloadChunk({x, z});
            // Sur
            for(int z = maxZ + 1; z <= oldMaxZ; z++) for(int x = oldMinX; x <= oldMaxX; x++) unloadChunk({x, z});
            //oeste
            for(int x = oldMinX; x < minX; x++) for(int z = minZ; z <= maxZ; z++) unloadChunk({x, z});
            //este
            for(int x = maxX + 1; x <= oldMaxX; x++) for(int z = minZ; z <= maxZ; z++) unloadChunk({x, z});

            //cargar chunks
            //norte
            for(int z = newMinZ; z < minZ; z++) for(int x = newMinX; x <= newMaxX; x++) loadChunk({x, z});
            //sur
            for(int z = maxZ + 1; z <= newMaxZ; z++) for(int x = newMinX; x <= newMaxX; x++) loadChunk({x, z});
            //oeste
            for(int x = newMinX; x < minX; x++) for(int z = minZ; z <= maxZ; z++) loadChunk({x, z});
            //este
            for(int x = maxX + 1; x <= newMaxX; x++) for(int z = minZ; z <= maxZ; z++) loadChunk({x, z});
        }
        lastPlayerChunkPos = actualPos;
    }

    // Actualizar meshes
    int done = 0;
    for(auto& [coord, ch] : chunks){
        if(!ch->dirty) continue;
        ch->updateMesh(*this);
        if(++done >= CHUNK_LOAD_PER_FRAME) break;
    }
}

void World::render(){
    for(auto& [coord, ch] : chunks) ch->draw();
}