#include "../include/Chunk.h"
#include "../include/World.h"

Chunk::Chunk(glm::ivec2 coord){
    this->worldPos  = coord;
    this->localPos  = glm::ivec3(coord.x * CHUNK_SIZE, 0, coord.y * CHUNK_SIZE);
}

void Chunk::generate(const FastNoise& noiseMap){
    for(int x = 0; x < CHUNK_SIZE; x++){
        for(int z = 0; z < CHUNK_SIZE; z++){
            int wx = localPos.x + x;
            int wz = localPos.z + z;

            float n = noiseMap.GetNoise((float)wx, (float)wz);
            n = (n + 1.0f) * 0.5f;

            int height = BASE_Y + (int)(n * AMPLITUDE);
            if(height > CHUNK_HEIGHT) height = CHUNK_HEIGHT;

            for(int y = 0; y < CHUNK_HEIGHT; y++){
                if(y > height)          blocks[x][y][z] = AIR;
                else if(y == height)    blocks[x][y][z] = GRASS;
                else if(y > height - 4) blocks[x][y][z] = DIRT;
                else                    blocks[x][y][z] = STONE;
            }
        }
    }
}

BlockType Chunk::getBlock(int x, int y, int z) const {
    if(!inBounds(x,y,z)) return AIR;
    return blocks[x][y][z];
}
void Chunk::setBlock(int x, int y, int z, BlockType t){
    if(inBounds(x,y,z)) blocks[x][y][z] = t;
}

void Chunk::updateMesh(const World& world){
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    for(int x = 0; x < CHUNK_SIZE; x++)
    for(int y = 0; y < CHUNK_HEIGHT; y++)
    for(int z = 0; z < CHUNK_SIZE; z++){
        BlockType b = blocks[x][y][z];
        if(b == AIR) continue;

        int wx = this->localPos.x + x, wy = this->localPos.y + y, wz = this->localPos.z + z;
        bool faces[6] = {
            !isSolid(world.getBlock(wx,   wy+1, wz  )), // top
            !isSolid(world.getBlock(wx,   wy-1, wz  )), // bottom
            !isSolid(world.getBlock(wx,   wy,   wz-1)), // north
            !isSolid(world.getBlock(wx,   wy,   wz+1)), // south
            !isSolid(world.getBlock(wx+1, wy,   wz  )), // east
            !isSolid(world.getBlock(wx-1, wy,   wz  ))  // west
        };
        addCube(vertices, indices, glm::ivec3(wx, wy, wz), b, faces);
    }

    bool first = !meshCreated;
    if(first){
        vao.Create();
        vbo.Create();
        ebo.Create();
        meshCreated = true;
    }

    vao.Bind();
    vbo.Update(vertices.data(), vertices.size() * sizeof(float));
    ebo.Update(indices.data(),  indices.size()  * sizeof(unsigned int)); // queda ligado al VAO
    if(first) applyVertexFormat(vao, vbo);
    vao.Unbind();   // NO desbindear el EBO antes de esto

    indexCount = (GLsizei)indices.size();
    dirty = false;
}

void Chunk::draw(){
    if(indexCount == 0) return;
    vao.Bind();
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
    vao.Unbind();
}