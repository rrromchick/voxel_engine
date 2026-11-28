#pragma once

#include <vector>
#include <array>
#include <memory>

struct Chunk;
struct Mesh;

struct ChunkMeshes {
    std::unique_ptr<Mesh> opaque_mesh;
    std::unique_ptr<Mesh> water_mesh;
};

struct VoxelRenderer {
    explicit VoxelRenderer(std::size_t capacity);
    ~VoxelRenderer() = default;

    VoxelRenderer(const VoxelRenderer &other) = delete;
    VoxelRenderer &operator=(const VoxelRenderer &other) = delete;
    VoxelRenderer(VoxelRenderer &&other) noexcept = default;
    VoxelRenderer &operator=(VoxelRenderer &&other) noexcept = default;

    ChunkMeshes render(Chunk *chunk, const std::vector<Chunk*> &chunks);

private:
    std::size_t capacity;
    std::vector<float> opaque_buffer;
    std::vector<float> water_buffer;
};
