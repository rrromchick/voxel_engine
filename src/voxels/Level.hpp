#pragma once

#include <vector>
#include <memory>
#include <cstdint>
#include <limits>
#include <cmath>
#include <optional>
#include <unordered_map>
#include <glm/vec3.hpp>

#include "Chunk.hpp"
#include "Mesh.hpp"

struct VoxelRenderer;
struct WorldFiles;

struct RaycastHit {
    glm::ivec3 voxel_pos;
    glm::ivec3 normal;
    uint8_t block_id;
};

struct ChunkPos {
    int x, y, z;

    bool operator==(const ChunkPos &other) const {
        return x == other.x && y == other.y && z == other.z;
    }
};

struct ChunkPosHash {
    std::size_t operator()(const ChunkPos &pos) const {
        std::size_t h1 = std::hash<int>{}(pos.x);
        std::size_t h2 = std::hash<int>{}(pos.y);
        std::size_t h3 = std::hash<int>{}(pos.z);
        return h1 ^ (h2 << 1) ^ (h3 << 2);
    }
};

struct Vec3iHash {
    std::size_t operator()(const glm::ivec3 &v) const {
        std::size_t h1 = std::hash<int>{}(v.x);
        std::size_t h2 = std::hash<int>{}(v.y);
        std::size_t h3 = std::hash<int>{}(v.z);
        return h1 ^ (h2 << 1) ^ (h3 << 2);
    }
};

struct Level {
    std::unordered_map<ChunkPos, std::unique_ptr<Chunk>, ChunkPosHash> chunks;
    std::unordered_map<ChunkPos, std::unique_ptr<Mesh>, ChunkPosHash> meshes;
    std::unordered_map<ChunkPos, std::unique_ptr<Mesh>, ChunkPosHash> water_meshes;
    std::unordered_map<glm::ivec3, uint8_t, Vec3iHash> pending_block_modifies;

    Level() = default;
    ~Level() = default;

    Level(const Level &other) = delete;
    Level(Level &&other) = default;
    Level &operator=(const Level &other) = delete;
    Level &operator=(Level &&other) = default;

    Chunk *get_chunk(int cx, int cy, int cz) const;
    Chunk *get_chunk_by_voxel(int world_x, int world_y, int world_z) const;

    voxel *get_voxel(int world_x, int world_y, int world_z) const;
    uint8_t get_voxel_id(int world_x, int world_y, int world_z) const;
    uint8_t get_light(int world_x, int world_y, int world_z, int channel) const;

    bool set_voxel(int world_x, int world_y, int world_z, uint8_t block_id);
    void set(int world_x, int world_y, int world_z, uint8_t block_id);

    bool load_visible(WorldFiles *world_files, const std::vector<glm::vec3> &player_positions);
    bool decorate_visible(const std::vector<glm::vec3> &player_positions);
    bool build_meshes(VoxelRenderer *renderer, const std::vector<glm::vec3> &player_positions);

    bool is_solid(int world_x, int world_y, int world_z) const;
    bool is_obstacle(int world_x, int world_y, int world_z) const;
    bool intersects_aabb(const glm::vec3 &min, const glm::vec3 &max) const;

    std::optional<RaycastHit> raycast(const glm::vec3 &origin, const glm::vec3 &dir, float max_distance) const;

    void ensure_loaded_around(int cx, int cy, int cz, int radius, WorldFiles *world_files);
    void unload_distant_chunks(const std::vector<glm::vec3> &player_positions, int max_chunk_distance);
};
