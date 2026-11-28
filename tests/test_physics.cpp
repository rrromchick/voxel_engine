#include <gtest/gtest.h>
#include <cstring>
#include <glm/glm.hpp>

#include "Global.hpp"
#include "Level.hpp"
#include "Chunk.hpp"
#include "Components.hpp"
#include "PhysicsSolver.hpp"

namespace {
    constexpr uint8_t SOLID_BLOCK = 1;
    std::unique_ptr<PhysicsSolver> physics_solver;

    struct PhysicsTestEnv : ::testing::Test {
        void SetUp() override {
            global.ecs = std::make_unique<ECS>();
            register_server_components(*global.ecs);
            global.ecs->level = std::make_unique<Level>();

            auto chunk = std::make_unique<Chunk>(0, 0, 0);
            std::memset(chunk->voxels.get(), 0, Chunk::VOLUME * sizeof(voxel));
            global.ecs->level->chunks[ChunkPos{0, 0, 0}] = std::move(chunk);

            physics_solver = std::make_unique<PhysicsSolver>(glm::vec3(0.0f, -16.0f, 0.0f));
        }

        void TearDown() override {
            global.ecs.reset();
        }

        void set_block(int x, int y, int z, uint8_t id) {
            if (auto *vox = global.ecs->level->get_voxel(x, y, z)) {
                vox->id = id;
            }
        }

        bool overlaps_obstacle(const glm::vec3 &feet_pos, const glm::vec3 &half) const {
            constexpr float eps = 0.001f;
            int min_x = static_cast<int>(std::floor(feet_pos.x - half.x + eps));
            int max_x = static_cast<int>(std::floor(feet_pos.x + half.x - eps));
            int min_y = static_cast<int>(std::floor(feet_pos.y + eps));
            int max_y = static_cast<int>(std::floor(feet_pos.y + half.y * 2.0f - eps));
            int min_z = static_cast<int>(std::floor(feet_pos.z - half.z + eps));
            int max_z = static_cast<int>(std::floor(feet_pos.z + half.z - eps));

            for (int x = min_x; x <= max_x; ++x) {
                for (int y = min_y; y <= max_y; ++y) {
                    for (int z = min_z; z <= max_z; ++z) {
                        if (global.ecs->level->is_obstacle(x, y, z)) {
                            return true;
                        }
                    }
                }
            }
            return false;
        }

        ECS::Object make_player(const glm::vec3 &feet_pos, const glm::vec3 &half = {0.3f, 0.9f, 0.3f}) {
            auto ent = global.ecs->create().value();
            auto &tr = ent.add<TransformComponent>();
            tr.position = feet_pos;
            auto &hb = ent.add<HitboxComponent>();
            hb.halfsize = half;
            hb.position = feet_pos + glm::vec3(0.0f, half.y, 0.0f);
            return ent;
        }
    };

    TEST_F(PhysicsTestEnv, PushAgainstWallDoesNotClipIntoSolidBlock) {
        for (int y = 0; y <= 2; ++y) {
            set_block(3, y, 2, SOLID_BLOCK);
        }

        auto a = make_player({2.1f, 0.0f, 2.2f});
        auto b = make_player({2.65f, 0.0f, 2.2f});

        EXPECT_FALSE(overlaps_obstacle(a.get<TransformComponent>().position, a.get<HitboxComponent>().halfsize));
        EXPECT_FALSE(overlaps_obstacle(b.get<TransformComponent>().position, b.get<HitboxComponent>().halfsize));
    }

    TEST_F(PhysicsTestEnv, PushedPlayerAgainstWallDoesNotClipOverMultipleTicks) {
        for (int x = 0; x <= 6; ++x) {
            for (int z = 0; z <= 6; ++z) {
                set_block(x, 0, z, SOLID_BLOCK);
            }
        }
        for (int y = 1; y <= 2; ++y) {
            set_block(3, y, 2, SOLID_BLOCK);
        }

        auto a = make_player({1.8f, 1.0f, 2.2f});
        auto b = make_player({2.7f, 1.0f, 2.2f});
        a.get<HitboxComponent>().velocity = {8.0f, 0.0f, 0.0f};

        PhysicsSolver solver({0.0f, -16.0f, 0.0f});
        for (int tick = 0; tick < 20; ++tick) {
            solver.step(0.05f, 4);
            physics_solver->resolve_collisions(*global.ecs);
        }

        EXPECT_FALSE(overlaps_obstacle(a.get<TransformComponent>().position, a.get<HitboxComponent>().halfsize));
        EXPECT_FALSE(overlaps_obstacle(b.get<TransformComponent>().position, b.get<HitboxComponent>().halfsize));
        EXPECT_LE(b.get<TransformComponent>().position.x + b.get<HitboxComponent>().halfsize.x, 3.0f);
    }

    TEST_F(PhysicsTestEnv, PlayerCanSwimUpFromOceanBottom) {
        for (int x = 0; x <= 5; ++x) {
            for (int z = 0; z <= 5; ++z) {
                set_block(x, 0, z, SOLID_BLOCK);
                for (int y = 1; y <= 6; ++y) {
                    set_block(x, y, z, BlockId::WATER);
                }
            }
        }

        auto player = make_player({2.5f, 1.0f, 2.5f});
        player.get<HitboxComponent>().grounded = true;
        auto &input = player.add<PlayerInputComponent>();
        input.is_swimming_up = true;

        for (int tick = 0; tick < 20; ++tick) {
            physics_solver->step(0.05f, 4);
        }

        const auto &pos = player.get<TransformComponent>().position;
        const auto &hb = player.get<HitboxComponent>();
        EXPECT_GT(pos.y, 1.5f);
        EXPECT_FALSE(hb.grounded);
        EXPECT_FALSE(overlaps_obstacle(pos, hb.halfsize));
    }
}
