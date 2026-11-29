#include "StateGame.hpp"
#include "Texture.hpp"
#include "Global.hpp"
#include "Block.hpp"
#include "Shader.hpp"
#include "Mesh.hpp"
#include "LineBatch.hpp"
#include "Window.hpp"
#include "Level.hpp"
#include "Lighting.hpp"
#include "WorldFiles.hpp"
#include "WorldGenerator.hpp"
#include "Player.hpp"
#include "Lightmap.hpp"
#include "Animator.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/glm.hpp>
#include <algorithm>
#include <iostream>
#include <array>
#include <thread>

constexpr std::array<float, 8> vertices = {
    -0.01f, -0.01f,
     0.01f,  0.01f,
    -0.01f,  0.01f,
     0.01f, -0.01f,
};

constexpr std::array<int, 2> attrs = { 2, 0 };

static float block_action_cooldown = 0.0f;

static constexpr int RENDER_DISTANCE = 2;

static void setup_definitions() {
    global.blocks[BlockId::AIR] = std::make_unique<Block>(BlockId::AIR, 0);
    global.blocks[BlockId::AIR]->draw_group = 1;
    global.blocks[BlockId::AIR]->light_passing = true;
    global.blocks[BlockId::AIR]->obstacle = false;

    global.blocks[BlockId::GRASS] = std::make_unique<Block>(BlockId::GRASS, 16);
    global.blocks[BlockId::GRASS]->texture_faces[3] = 1;
    global.blocks[BlockId::GRASS]->texture_faces[2] = 2;

    global.blocks[BlockId::DIRT] = std::make_unique<Block>(BlockId::DIRT, 2);

    global.blocks[BlockId::LAMP] = std::make_unique<Block>(BlockId::LAMP, 3);
    global.blocks[BlockId::LAMP]->emission[0] = 15;
    global.blocks[BlockId::LAMP]->emission[1] = 14;
    global.blocks[BlockId::LAMP]->emission[2] = 13;

    global.blocks[BlockId::STONE] = std::make_unique<Block>(BlockId::STONE, 6);
    global.blocks[BlockId::SAND] = std::make_unique<Block>(BlockId::SAND, 5);
    global.blocks[BlockId::GRAVEL] = std::make_unique<Block>(BlockId::GRAVEL, 8);

    global.blocks[BlockId::WATER] = std::make_unique<Block>(BlockId::WATER, 7);
    global.blocks[BlockId::WATER]->draw_group = 3;
    global.blocks[BlockId::WATER]->light_passing = true;
    global.blocks[BlockId::WATER]->obstacle = false;

    global.blocks[BlockId::CLAY] = std::make_unique<Block>(BlockId::CLAY, 8);

    global.blocks[BlockId::LOG] = std::make_unique<Block>(BlockId::LOG, 9);
    global.blocks[BlockId::LOG]->texture_faces[2] = 17;
    global.blocks[BlockId::LOG]->texture_faces[3] = 17;

    global.blocks[BlockId::LEAVES] = std::make_unique<Block>(BlockId::LEAVES, 10);
    global.blocks[BlockId::LEAVES]->draw_group = 2;
    global.blocks[BlockId::LEAVES]->light_passing = true;

    global.blocks[BlockId::ROSE] = std::make_unique<Block>(BlockId::ROSE, 11);
    global.blocks[BlockId::ROSE]->draw_group = 2;
    global.blocks[BlockId::ROSE]->light_passing = true;
    global.blocks[BlockId::ROSE]->obstacle = false;
    global.blocks[BlockId::ROSE]->model = BlockModel::PLANT;

    global.blocks[BlockId::BUTTERCUP] = std::make_unique<Block>(BlockId::BUTTERCUP, 12);
    global.blocks[BlockId::BUTTERCUP]->draw_group = 2;
    global.blocks[BlockId::BUTTERCUP]->light_passing = true;
    global.blocks[BlockId::BUTTERCUP]->obstacle = false;
    global.blocks[BlockId::BUTTERCUP]->model = BlockModel::PLANT;

    global.blocks[BlockId::COAL] = std::make_unique<Block>(BlockId::COAL, 13);
    global.blocks[BlockId::COPPER] = std::make_unique<Block>(BlockId::COPPER, 14);

    global.blocks[BlockId::LAVA] = std::make_unique<Block>(BlockId::LAVA, 15);
    global.blocks[BlockId::LAVA]->draw_group = 3;
    global.blocks[BlockId::LAVA]->light_passing = true;
    global.blocks[BlockId::LAVA]->obstacle = false;
    global.blocks[BlockId::LAVA]->emission[0] = 15;
    global.blocks[BlockId::LAVA]->emission[1] = 8;
    global.blocks[BlockId::LAVA]->emission[2] = 2;
}

static bool init_assets() {
    global.shader = Shader::load("res/shaders/main.glslv", "res/shaders/main.glslf");
    if (!global.shader) return false;

    global.crosshair_shader = Shader::load("res/shaders/crosshair.glslv", "res/shaders/crosshair.glslf");
    if (!global.crosshair_shader) return false;

    global.lines_shader = Shader::load("res/shaders/lines.glslv", "res/shaders/lines.glslf");
    if (!global.lines_shader) return false;

    global.entity_shader = Shader::load("res/shaders/entity.glslv", "res/shaders/main.glslf");
    if (!global.entity_shader) return false;

    global.sky_shader = Shader::load("res/shaders/sky.glslv", "res/shaders/sky.glslf");
    if (!global.sky_shader) return false;

    std::vector<float> sky_box_vertices = {
        -1.0f,  1.0f, -1.0f,   -1.0f, -1.0f, -1.0f,    1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,    1.0f,  1.0f, -1.0f,   -1.0f,  1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,   -1.0f, -1.0f, -1.0f,   -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f,  1.0f,   -1.0f, -1.0f,  1.0f,   -1.0f,  1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,    1.0f, -1.0f,  1.0f,    1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,    1.0f,  1.0f, -1.0f,    1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,    1.0f, -1.0f,  1.0f,    1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,   -1.0f,  1.0f,  1.0f,   -1.0f, -1.0f,  1.0f,
        -1.0f,  1.0f, -1.0f,    1.0f,  1.0f, -1.0f,    1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,   -1.0f,  1.0f,  1.0f,   -1.0f,  1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,   -1.0f, -1.0f,  1.0f,    1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,    1.0f, -1.0f, -1.0f,   -1.0f, -1.0f, -1.0f
    };

    std::vector<int> sky_attrs = { 3, 0, 0 };
    global.sky_mesh = std::make_unique<Mesh>(sky_box_vertices, sky_attrs);

    global.texture = std::make_unique<Texture>("res/images/texture_atlas.png");
    if (!global.texture) return false;

    global.heart_texture = std::make_unique<Texture>("res/images/heart_atlas.png");
    return global.heart_texture != nullptr;
}

static bool intersect_ray_aabb(const glm::vec3 &ray_origin, const glm::vec3 &ray_dir,
    const glm::vec3 &box_min, const glm::vec3 &box_max, float &t_out) {
    float tmin = 0.0f;
    float tmax = 100.0f;

    for (int i = 0; i < 3; i++) {
        if (std::abs(ray_dir[i]) < 0.00001f) {
            if (ray_origin[i] < box_min[i] || ray_origin[i] > box_max[i]) {
                return false;
            }
        } else {
            float ood = 1.0f / ray_dir[i];
            float t1 = (box_min[i] - ray_origin[i]) * ood;
            float t2 = (box_max[i] - ray_origin[i]) * ood;

            if (t1 > t2) std::swap(t1, t2);
            tmin = std::max(tmin, t1);
            tmax = std::min(tmax, t2);

            if (tmin > tmax) return false;
        }
    }
    t_out = tmin;
    return true;
}

void StateGame::request_entity_spawn(const glm::vec3 &spawn_pos, uint32_t db_id, const std::string &username) {
    if (!server_conn || !server_conn->is_open()) return;

    Packet packet(PacketType::EntitySpawn);
    packet.write_vec3(spawn_pos);
    packet.write<uint32_t>(db_id);
    packet.write_string(username); 
    server_conn->send_packet(packet);
}

void StateGame::init() {
    setup_definitions();
    init_assets();

    player_model = std::make_shared<VoxelModel>();
    head = std::make_shared<VoxelModel>();
    torso = std::make_shared<VoxelModel>();
    left_hand = std::make_shared<VoxelModel>();
    right_hand = std::make_shared<VoxelModel>();
    left_foot = std::make_shared<VoxelModel>();
    right_foot = std::make_shared<VoxelModel>();
    
    player_model->load_from_vox("res/vox/Steve.vox");
    head->load_from_vox("res/vox/head.vox");
    torso->load_from_vox("res/vox/torso.vox");
    left_hand->load_from_vox("res/vox/left_hand.vox");
    right_hand->load_from_vox("res/vox/right_hand.vox");
    left_foot->load_from_vox("res/vox/left_foot.vox");
    right_foot->load_from_vox("res/vox/right_foot.vox");

    global.ecs = std::make_unique<ECS>();
    register_client_components(*global.ecs);

    global.generator = std::make_unique<WorldGenerator>();
    global.world_files = std::make_unique<WorldFiles>("world/", REGION_VOL * (Chunk::VOLUME * 2 + 8));
    global.ecs->level = std::make_unique<Level>();

    renderer = std::make_unique<VoxelRenderer>(1024 * 1024);
    global.line_batch = std::make_unique<LineBatch>(4096);
    global.crosshair = std::make_unique<Mesh>(vertices, attrs);
    global.lighting = std::make_unique<Lighting>();

    camera = std::make_unique<Camera>(player_data.position + glm::vec3(0.0f, 1.6f, 0.0f), glm::radians(90.0f));
    player = Player::create(player_data.position);

    request_entity_spawn(player_data.position, player_data.id, player_data.username);

    global.ecs->level->ensure_loaded_around(
        static_cast<int>(std::floor(camera->position.x / Chunk::WIDTH)),
        static_cast<int>(std::floor(camera->position.y / Chunk::HEIGHT)),
        static_cast<int>(std::floor(camera->position.z / Chunk::DEPTH)),
        2,
        global.world_files.get()
    );

    if (global.lighting) {
        for (const auto &[pos, chunk] : global.ecs->level->chunks) {
            if (chunk) {
                global.lighting->on_chunk_loaded(chunk->x, chunk->y, chunk->z);
            }
        }
        global.lighting->solve();
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(global.window->get_handle(), true);
    ImGui_ImplOpenGL3_Init("#version 330");
}

void StateGame::process_network_packets() {
    if (!server_conn || !server_conn->is_open()) return;

    global.network->update();
    auto packets = server_conn->poll_packets();
    
    for (auto &packet : packets) {
        packet.reset_read();
        switch (packet.get_type()) {
            case PacketType::EntitySpawn: {
                auto spawned_id = packet.read<uint32_t>();
                glm::vec3 initial_pos = packet.read_vec3();
                bool is_local = packet.read<bool>();
                std::string username = packet.read_string();

                if (is_local && spawned_id == 0xFFFFFFFF && username == "ALREADY_LOGGED_IN") {
                    std::cerr << "[Client] Login rejected: This account is already logged in.\n";
                    login_rejected = true; 
                    if (server_conn && server_conn->is_open()) {
                        server_conn->close();
                    }
                    break;
                }

                std::vector<uint8_t> received_inventory;
                if (is_local) {
                    uint16_t inv_size = packet.read<uint16_t>();
                    received_inventory.resize(inv_size);
                    for (uint16_t i = 0; i < inv_size; i++) {
                        received_inventory[i] = packet.read<uint8_t>();
                    }
                }

                if (spawned_id >= global.ecs->size) {
                    global.ecs->resize(spawned_id + 16);
                }

                ECS::Object obj { global.ecs.get(), static_cast<EntityId>(spawned_id) };
                if (obj.has<NameComponent>()) {
                    obj.get<NameComponent>().name = username;
                } else {
                    obj.add<NameComponent>(NameComponent(username));
                }

                if (is_local) {
                    local_player_id = spawned_id;
                    has_spawned = true;

                    player = Player(global.ecs.get(), static_cast<EntityId>(spawned_id));
                    if (!player.has<TransformComponent>()) player.add<TransformComponent>();
                    if (!player.has<HitboxComponent>()) {
                        auto &hb = player.add<HitboxComponent>();
                        hb.halfsize = glm::vec3(0.3f, 0.9f, 0.3f);
                    }
                    
                    if (!player.has<PlayerInputComponent>()) player.add<PlayerInputComponent>();
                    
                    if (!player.has<HealthComponent>()) {
                        auto &hc = player.add<HealthComponent>();
                        hc.health = player_data.health;
                    }
                    
                    auto &inv = player.has<InventoryComponent>() ? player.get<InventoryComponent>() : player.add<InventoryComponent>();
                    if (!received_inventory.empty()) {
                        inv.deserialize_inventory(received_inventory);
                    } else {
                        inv.slots[0] = { BlockId::GRASS, 64 };
                        inv.slots[1] = { BlockId::DIRT, 64 };
                        inv.slots[2] = { BlockId::STONE, 64 };
                        inv.slots[3] = { BlockId::LAMP, 16 };
                        inv.slots[4] = { BlockId::LOG, 32 };
                    }

                    if (player.has<RenderComponent>()) player.remove<RenderComponent>();

                    target_position = initial_pos;
                    player.transform().position = target_position;
                    player.hitbox().position = target_position + glm::vec3(0.0f, player.hitbox().halfsize.y, 0.0f);
                    camera->position = target_position + glm::vec3(0.0f, 1.6f, 0.0f);

                    auto scx = static_cast<int>(std::floor(initial_pos.x / Chunk::WIDTH));
                    auto scy = static_cast<int>(std::floor(initial_pos.y / Chunk::HEIGHT));
                    auto scz = static_cast<int>(std::floor(initial_pos.z / Chunk::DEPTH));

                    global.ecs->level->ensure_loaded_around(
                        scx, scy, scz, RENDER_DISTANCE, global.world_files.get()
                    );

                    for (int dy = -1; dy <= 1; dy++) {
                        for (int dz = -1; dz <= 1; dz++) {
                            for (int dx = -1; dx <= 1; dx++) {
                                global.ecs->level->ensure_loaded_around(scx + dx, scy + dy, scz + dz, 0, global.world_files.get());
                            }
                        }
                    }
                } else {
                    ECS::Object obj { global.ecs.get(), static_cast<EntityId>(spawned_id) };
                    if (!obj.has<TransformComponent>()) {
                        auto &trans = obj.add<TransformComponent>();
                        trans.position = initial_pos;
                        trans.rotation = glm::vec3(0.0f);
                    }
                    if (!obj.has<HitboxComponent>()) {
                        auto &hb = obj.add<HitboxComponent>();
                        hb.halfsize = glm::vec3(0.3f, 0.9f, 0.3f);
                        hb.position = initial_pos + glm::vec3(0.0f, hb.halfsize.y, 0.0f);
                    }
                    if (!obj.has<HealthComponent>()) {
                        obj.add<HealthComponent>();
                    }
                    if (!obj.has<RenderComponent>()) {
                        auto &rc = obj.add<RenderComponent>(RenderComponent(player_model));
                        rc.visible = true;
                    }
                }
                break;
            }
            case PacketType::EntityDespawn: {
                auto despawned_id = packet.read<uint32_t>();
                if (despawned_id < global.ecs->size) {
                    ECS::Object obj { global.ecs.get(), static_cast<EntityId>(despawned_id) };
                    if (obj.has<RenderComponent>()) obj.remove<RenderComponent>();
                    if (obj.has<TransformComponent>()) obj.remove<TransformComponent>();
                    if (obj.has<HitboxComponent>()) obj.remove<HitboxComponent>();
                    
                    global.ecs->destroy(obj);
                }
                break;
            }
            case PacketType::EntityStateUpdate: {
                auto entity_id = packet.read<uint32_t>();
                auto pos = packet.read_vec3();
                auto vel = packet.read_vec3();
                auto rot = packet.read_vec3();

                if (has_spawned && entity_id == local_player_id) {
                    target_position = pos;
                    player.hitbox().velocity = vel;
                } else {
                    if (entity_id >= global.ecs->size) {
                        global.ecs->resize(entity_id + 16);
                    }

                    ECS::Object obj { global.ecs.get(), static_cast<EntityId>(entity_id) };

                    if (!obj.has<TransformComponent>()) {
                        obj.add<TransformComponent>();
                    }
                    if (!obj.has<HitboxComponent>()) {
                        auto &hb = obj.add<HitboxComponent>();
                        hb.halfsize = glm::vec3(0.3f, 0.9f, 0.3f);
                    }
                    if (!obj.has<RenderComponent>()) {
                        auto &rc = obj.add<RenderComponent>(RenderComponent(player_model));
                        rc.visible = true; 
                    }

                    auto &trans = obj.get<TransformComponent>();
                    trans.position = pos;
                    trans.rotation = rot;

                    auto &hb = obj.get<HitboxComponent>();
                    hb.position = pos + glm::vec3(0.0f, hb.halfsize.y, 0.0f);
                    hb.velocity = vel; 
                }
                break;
            }
            case PacketType::BlockModify: {
                auto x = packet.read<int32_t>();
                auto y = packet.read<int32_t>();
                auto z = packet.read<int32_t>();
                auto block_id = packet.read<uint8_t>();
                uint32_t modifying_player_id = packet.read<uint32_t>();
                uint8_t broken_block_id = packet.read<uint8_t>();

                if (global.ecs->level) {
                    bool success = global.ecs->level->set_voxel(x, y, z, block_id);

                    if (!success) {
                        global.ecs->level->pending_block_modifies[glm::ivec3(x, y, z)] = block_id;
                    } else {
                        int cx = static_cast<int>(std::floor(static_cast<float>(x) / Chunk::WIDTH));
                        int cy = static_cast<int>(std::floor(static_cast<float>(y) / Chunk::HEIGHT));
                        int cz = static_cast<int>(std::floor(static_cast<float>(z) / Chunk::DEPTH));

                        int lx = (x % Chunk::WIDTH + Chunk::WIDTH) % Chunk::WIDTH;
                        int ly = (y % Chunk::HEIGHT + Chunk::HEIGHT) % Chunk::HEIGHT;
                        int lz = (z % Chunk::DEPTH + Chunk::DEPTH) % Chunk::DEPTH;

                        auto* central_chunk = global.ecs->level->get_chunk(cx, cy, cz);
                        if (central_chunk) {
                            central_chunk->modified = true;
                        }

                        auto invalidate_neighbor = [&](int ox, int oy, int oz) {
                            auto* n_chunk = global.ecs->level->get_chunk(cx + ox, cy + oy, cz + oz);
                            if (n_chunk) {
                                n_chunk->modified = true;
                            }
                        };

                        if (lx == 0) invalidate_neighbor(-1, 0, 0);
                        if (lx == Chunk::WIDTH - 1) invalidate_neighbor(1, 0, 0);
                        if (ly == 0) invalidate_neighbor(0, -1, 0);
                        if (ly == Chunk::HEIGHT - 1) invalidate_neighbor(0, 1, 0);
                        if (lz == 0) invalidate_neighbor(0, 0, -1);
                        if (lz == Chunk::DEPTH - 1) invalidate_neighbor(0, 0, 1);

                        if (global.lighting) {
                            global.lighting->on_block_set(x, y, z, block_id);
                            global.lighting->solve();
                        }
                    }
                }

                if (has_spawned && modifying_player_id == local_player_id) {
                    ECS::Object player_obj { global.ecs.get(), static_cast<EntityId>(local_player_id) };
                    if (player_obj.is_valid() && player_obj.has<InventoryComponent>()) {
                        auto &inv = player_obj.get<InventoryComponent>();
                        if (block_id == 0) {
                            if (broken_block_id != 0) {
                                inv.add_item(broken_block_id, 1);
                            }
                        } else {
                            inv.consume_active_item();
                        }
                    }
                }
                break;
            }
            case PacketType::EntityAttack: {
                auto attacker_id = packet.read<uint32_t>();
                auto target_id = packet.read<uint32_t>();

                entity_animators[attacker_id].trigger_attack();

                ECS::Object target_obj { global.ecs.get(), static_cast<EntityId>(target_id) };
                if (target_obj.is_valid() && target_obj.has<HealthComponent>()) {
                    auto &health_comp = target_obj.get<HealthComponent>();
                    health_comp.remove_health(1); 

                    if (target_id == local_player_id) {
                        std::cout << "[Combat] Took damage! Health left: " << static_cast<int>(health_comp.health) << std::endl;
                    }
                }
                break;
            }
            case PacketType::TimeSync: {
                float exact_server_time = packet.read<float>();

                if (std::abs(client_world_time - exact_server_time) > 1000.0f) {
                    client_world_time = exact_server_time;
                } else {
                    client_world_time = glm::mix(client_world_time, exact_server_time, 0.3f);
                }
                break;
            }
            default:
                break;
        }
    }
}

void StateGame::render() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float time_angle = (client_world_time / 24000.0f) * glm::two_pi<float>();
    glm::vec3 sun_direction = glm::normalize(glm::vec3(
        glm::cos(time_angle),
        glm::sin(time_angle),
        0.0f
    ));

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    global.sky_shader->use();
    global.sky_shader->uniform_matrix("u_view", camera->get_view());
    global.sky_shader->uniform_matrix("u_proj", camera->get_projection());
    global.sky_shader->uniform_3f("u_sun_dir", sun_direction.x, sun_direction.y, sun_direction.z);
    global.sky_shader->uniform_1f("u_time", client_world_time);

    if (global.sky_mesh) global.sky_mesh->draw(GL_TRIANGLES);
    
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);

    global.shader->use();
    float intensity = glm::clamp(sun_direction.y * 1.5f + 0.1f, 0.05f, 1.0f);
    global.shader->uniform_1f("u_skylight_intensity", intensity);
    global.shader->uniform_matrix("u_projview", camera->get_projection() * camera->get_view());
    global.shader->uniform_1f("u_gamma", 2.2f);
    global.shader->uniform_3f("u_sky_light_color", 0.2f, 0.3f, 0.4f);
    global.shader->uniform_1f("u_time", static_cast<float>(glfwGetTime()));

    const auto cam_cx = static_cast<int>(std::floor(camera->position.x / Chunk::WIDTH));
    const auto cam_cy = static_cast<int>(std::floor(camera->position.y / Chunk::HEIGHT));
    const auto cam_cz = static_cast<int>(std::floor(camera->position.z / Chunk::DEPTH));

    global.texture->bind();
    auto *level = global.ecs->level.get();

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    for (auto &[pos, chunk] : level->chunks) {
        if (!chunk) continue;

        if (std::abs(pos.x - cam_cx) > RENDER_DISTANCE || 
            std::abs(pos.y - cam_cy) > RENDER_DISTANCE ||
            std::abs(pos.z - cam_cz) > RENDER_DISTANCE) {
            continue;
        }

        auto mesh_it = level->meshes.find(pos);
        if (mesh_it == level->meshes.end() || !mesh_it->second) continue;

        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(
            chunk->x * Chunk::WIDTH + 0.5f,
            chunk->y * Chunk::HEIGHT + 0.5f,
            chunk->z * Chunk::DEPTH + 0.5f));
        
        global.shader->uniform_matrix("u_model", model);
        mesh_it->second->draw(GL_TRIANGLES);
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    struct RenderChunkEntry {
        Chunk *chunk;
        Mesh *mesh;
        float dist_sq;
    };

    std::vector<RenderChunkEntry> sorted_water_chunks;
    sorted_water_chunks.reserve(level->chunks.size());

    for (auto &[pos, chunk] : level->chunks) {
        if (!chunk) continue;

        if (std::abs(pos.x - cam_cx) > RENDER_DISTANCE || 
            std::abs(pos.y - cam_cy) > RENDER_DISTANCE ||
            std::abs(pos.z - cam_cz) > RENDER_DISTANCE) {
            continue;
        }

        auto mesh_it = level->water_meshes.find(pos);
        if (mesh_it == level->water_meshes.end() || !mesh_it->second) continue;

        glm::vec3 chunk_center(
            (chunk->x + 0.5f) * Chunk::WIDTH,
            (chunk->y + 0.5f) * Chunk::HEIGHT,
            (chunk->z + 0.5f) * Chunk::DEPTH
        );
        glm::vec3 diff = chunk_center - camera->position;
        sorted_water_chunks.push_back({ chunk.get(), mesh_it->second.get(), glm::dot(diff, diff) });
    }

    std::sort(sorted_water_chunks.begin(), sorted_water_chunks.end(),
        [](const RenderChunkEntry &a, const RenderChunkEntry &b) {
            return a.dist_sq > b.dist_sq;
        });

    for (const auto &entry : sorted_water_chunks) {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(
            entry.chunk->x * Chunk::WIDTH + 0.5f,
            entry.chunk->y * Chunk::HEIGHT + 0.5f,
            entry.chunk->z * Chunk::DEPTH + 0.5f));

        global.shader->uniform_matrix("u_model", model);
        entry.mesh->draw(GL_TRIANGLES);
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);   

    global.entity_shader->use();
    global.entity_shader->uniform_matrix("u_projview", camera->get_projection() * camera->get_view());
    global.entity_shader->uniform_1f("u_gamma", 2.2f);
    global.entity_shader->uniform_3f("u_sky_light_color", 0.2f, 0.3f, 0.4f);
    global.entity_shader->uniform_1f("u_skylight_intensity", intensity);
    global.entity_shader->uniform_1f("u_time", 0.0f);

    for (std::size_t i = 0; i < global.ecs->size; i++) {
        auto current_id = static_cast<EntityId>(i);
        if (has_spawned && current_id == local_player_id) continue;

        ECS::Object obj { global.ecs.get(), current_id };
        if (!obj.is_valid() || !obj.has<TransformComponent>()) continue;

        auto &trans_comp = obj.get<TransformComponent>();

        glm::vec3 velocity(0.0f);
        if (obj.has<HitboxComponent>()) {
            velocity = obj.get<HitboxComponent>().velocity;
        }

        float dt = static_cast<float>(global.window->frame_delta) / 1'000'000'000.0f;

        auto &animator = entity_animators[current_id];
        animator.update(velocity, dt);
        auto limbs = animator.get_limb_angles();

        auto px = static_cast<int>(std::floor(trans_comp.position.x));
        auto py = static_cast<int>(std::floor(trans_comp.position.y + 0.5f));
        auto pz = static_cast<int>(std::floor(trans_comp.position.z));

        glm::vec3 block_light(0.0f);
        float sky_light = 1.0f;

        auto *chunk = level->get_chunk_by_voxel(px, py, pz);
        if (chunk && chunk->lightmap) {
            int lx = (px % Chunk::WIDTH + Chunk::WIDTH) % Chunk::WIDTH;
            int ly = (py % Chunk::HEIGHT + Chunk::HEIGHT) % Chunk::HEIGHT;
            int lz = (pz % Chunk::DEPTH + Chunk::DEPTH) % Chunk::DEPTH;

            block_light.r = chunk->lightmap->get(lx, ly, lz, 0) / 15.0f;
            block_light.g = chunk->lightmap->get(lx, ly, lz, 1) / 15.0f;
            block_light.b = chunk->lightmap->get(lx, ly, lz, 2) / 15.0f;
            sky_light     = chunk->lightmap->get(lx, ly, lz, 3) / 15.0f;
        }

        global.entity_shader->uniform_3f("u_env_block_light", block_light.r, block_light.g, block_light.b);
        global.entity_shader->uniform_1f("u_env_sky_light", sky_light);

        glm::vec3 aabb_size = player_model->tight_aabb.get_size();
        float scale_factor = 1.8f / std::max(aabb_size.y, 0.001f);

        glm::vec3 feet_pivot = glm::vec3(
            player_model->tight_aabb.min_bounds.x + aabb_size.x * 0.5f,
            player_model->tight_aabb.min_bounds.y, 
            player_model->tight_aabb.min_bounds.z + aabb_size.z * 0.5f
        );

        glm::mat4 base_model = glm::translate(glm::mat4(1.0f), trans_comp.position);
        base_model = glm::rotate(base_model, trans_comp.rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
        base_model = glm::scale(base_model, glm::vec3(scale_factor));
        base_model = glm::translate(base_model, -feet_pivot);

        auto draw_part = [&](std::shared_ptr<VoxelModel> model, const glm::vec3 &local_offset, float rotation_x, bool is_foot, bool is_hand) {
            if (!model) return;

            glm::mat4 part_mat = base_model;
            part_mat = glm::translate(part_mat, local_offset);

            if (is_foot) {
                float height = model->tight_aabb.get_size().y;
                part_mat = glm::translate(part_mat, glm::vec3(0.0f, height, 0.0f));
                part_mat = glm::rotate(part_mat, rotation_x, glm::vec3(1.0f, 0.0f, 0.0f));
                part_mat = glm::translate(part_mat, glm::vec3(0.0f, -height, 0.0f));
            } else if (is_hand) {
                float top_y = model->tight_aabb.max_bounds.y;
                part_mat = glm::translate(part_mat, glm::vec3(0.0f, top_y, 0.0f));
                part_mat = glm::rotate(part_mat, rotation_x, glm::vec3(1.0f, 0.0f, 0.0f));
                part_mat = glm::translate(part_mat, glm::vec3(0.0f, -top_y, 0.0f));
            } else {
                part_mat = glm::rotate(part_mat, rotation_x, glm::vec3(1.0f, 0.0f, 0.0f));
            }

            global.entity_shader->uniform_matrix("u_model", part_mat);
            model->draw();
        };

        draw_part(torso,      glm::vec3(0.0f, 0.45f, 0.0f),  0.0f,               false, false);
        draw_part(head,       glm::vec3(0.0f, 1.10f, 0.0f),  0.0f,               false, false);
        draw_part(left_hand,  glm::vec3(-0.25f, 1.05f, 0.0f), limbs.left_hand,  false, true);
        draw_part(right_hand, glm::vec3( 0.25f, 1.05f, 0.0f), limbs.right_hand, false, true);
        draw_part(left_foot,  glm::vec3(-0.08f, 0.22f, 0.0f), limbs.left_foot,  true,  false);
        draw_part(right_foot, glm::vec3( 0.08f, 0.22f, 0.0f), limbs.right_foot, true,  false);
    }

    global.crosshair_shader->use();
    global.crosshair->draw(GL_LINES);

    global.lines_shader->use();
    global.lines_shader->uniform_matrix("u_projview", camera->get_projection() * camera->get_view());
    glLineWidth(2.0f);
    global.line_batch->render();
}

void StateGame::send_player_state() {
    if (!server_conn || !server_conn->is_open() || !has_spawned) return;

    auto *keyboard = global.window->get_keyboard();
    bool is_grabbed = global.window->grabbed;

    auto &pos = player.transform().position;
    uint8_t current_block = global.ecs->level ? global.ecs->level->get_voxel_id(
        static_cast<int>(std::floor(pos.x)),
        static_cast<int>(std::floor(pos.y)),
        static_cast<int>(std::floor(pos.z))) : 0;
    
    bool in_fluid = (current_block == BlockId::WATER || current_block == BlockId::LAVA);
    bool space_down = is_grabbed && keyboard->keys[GLFW_KEY_SPACE].down;

    uint8_t current_health = player.has<HealthComponent>() ? player.get<HealthComponent>().health : 20;

    Packet packet(PacketType::PlayerState);
    packet.write<bool>(is_grabbed && keyboard->keys[GLFW_KEY_W].down);
    packet.write<bool>(is_grabbed && keyboard->keys[GLFW_KEY_S].down);
    packet.write<bool>(is_grabbed && keyboard->keys[GLFW_KEY_A].down);
    packet.write<bool>(is_grabbed && keyboard->keys[GLFW_KEY_D].down);
    packet.write<bool>(space_down);
    packet.write<bool>(is_grabbed && keyboard->keys[GLFW_KEY_LEFT_CONTROL].down);
    packet.write<bool>(is_grabbed && keyboard->keys[GLFW_KEY_LEFT_SHIFT].down);

    packet.write<bool>(in_fluid && space_down);
    packet.write<float>(cam_x);
    packet.write<float>(cam_y);
    packet.write<uint8_t>(current_health);

    server_conn->send_packet(packet);
}

void StateGame::tick() {
    auto *wnd = global.window.get();
    wnd->get_mouse()->tick();
    wnd->get_keyboard()->tick();
    
    send_player_state();
}

void StateGame::update() {
    process_network_packets();

    auto *wnd = global.window.get();
    auto *keyboard = wnd->get_keyboard();
    auto *mouse = wnd->get_mouse();
    auto *level = global.ecs->level.get();

    if (keyboard->keys[GLFW_KEY_ESCAPE].pressed) wnd->set_should_close(true);
    
    if (keyboard->keys[GLFW_KEY_E].pressed) {
        show_inventory = !show_inventory;
        wnd->set_grabbed(!show_inventory);
    }

    if (keyboard->keys[GLFW_KEY_TAB].pressed) {
        wnd->set_grabbed(!global.window->grabbed);
        if (!global.window->grabbed) show_inventory = false;
    }

    if (player.has<InventoryComponent>()) {
        auto &inv = player.get<InventoryComponent>();
        for (int i = 0; i < static_cast<int>(HOTBAR_SIZE); i++) {
            if (keyboard->keys[GLFW_KEY_1 + i].pressed) {
                inv.selected_slot = static_cast<uint8_t>(i);
            }
        }
    }

    float dt = static_cast<float>(wnd->frame_delta) / 1'000'000'000.0f;
    dt = std::min<float>(dt, 0.05f);

    if (block_action_cooldown > 0.0f) {
        block_action_cooldown -= dt;
    }

    float lerp_factor = std::min(20.0f * dt, 1.0f);
    player.transform().position = glm::mix(player.transform().position, target_position, lerp_factor);

    auto &player_pos = player.transform().position;
    camera->position = player_pos + glm::vec3(0.0f, 1.6f, 0.0f);

    std::vector<glm::vec3> player_positions = { camera->position };

    auto current_chunk_x = static_cast<int>(std::floor(camera->position.x / Chunk::WIDTH));
    auto current_chunk_y = static_cast<int>(std::floor(camera->position.y / Chunk::HEIGHT));
    auto current_chunk_z = static_cast<int>(std::floor(camera->position.z / Chunk::DEPTH));

    level->ensure_loaded_around(
        current_chunk_x, current_chunk_y, current_chunk_z,
        RENDER_DISTANCE, global.world_files.get()
    );

    for (int i = 0; i < 4; ++i) {
        if (!level->decorate_visible(player_positions)) break;
    }
    for (int i = 0; i < 4; ++i) {
        if (!level->build_meshes(renderer.get(), player_positions)) break;
    }

    if (wnd->grabbed && !show_inventory) {
        float sensitivity = 1.5f;
        cam_x += (-mouse->delta.x / wnd->get_size().x) * sensitivity;
        cam_y += (-mouse->delta.y / wnd->get_size().y) * sensitivity;
        cam_y = glm::clamp(cam_y, -glm::half_pi<float>() + 0.1f, glm::half_pi<float>() - 0.1f);

        camera->rotation = glm::mat4(1.0f);
        camera->rotate(cam_y, cam_x, 0);

        float max_reach = 5.0f;
        float block_hit_dist = max_reach;

        auto block_hit = level->raycast(camera->position, camera->front, max_reach);
        if (block_hit) {
            block_hit_dist = glm::distance(camera->position, glm::vec3(block_hit->voxel_pos) + glm::vec3(0.5f));
        }

        EntityId hit_entity_id = static_cast<EntityId>(-1);
        float closest_entity_dist = block_hit_dist;

        for (std::size_t i = 0; i < global.ecs->size; i++) {
            EntityId current_id = static_cast<EntityId>(i);
            if (has_spawned && current_id == local_player_id) continue;

            ECS::Object obj { global.ecs.get(), current_id };
            if (!obj.is_valid() || !obj.has<HitboxComponent>() || !obj.has<TransformComponent>()) continue;

            auto &hb = obj.get<HitboxComponent>();
            glm::vec3 box_min = hb.position - hb.halfsize;
            glm::vec3 box_max = hb.position + hb.halfsize;

            float t = 0.0f;
            if (intersect_ray_aabb(camera->position, camera->front, box_min, box_max, t)) {
                if (t < closest_entity_dist) {
                    closest_entity_dist = t;
                    hit_entity_id = current_id;
                }
            }
        }

        if (block_hit && hit_entity_id == static_cast<EntityId>(-1)) {
            global.line_batch->box(
                block_hit->voxel_pos.x + 0.5f, block_hit->voxel_pos.y + 0.5f, block_hit->voxel_pos.z + 0.5f,
                1.005f, 1.005f, 1.005f, 0.0f, 0.0f, 0.0f, 0.5f);
        }

        static float attack_cooldown = 0.0f;
        if (attack_cooldown > 0.0f) attack_cooldown -= dt;

        if (block_action_cooldown <= 0.0f) {
            if (mouse->buttons[GLFW_MOUSE_BUTTON_1].down) { 
                if (hit_entity_id != static_cast<EntityId>(-1)) {
                    if (attack_cooldown <= 0.0f) {
                        Packet attack_packet(PacketType::EntityAttack);
                        attack_packet.write<uint32_t>(static_cast<uint32_t>(hit_entity_id));
                        server_conn->send_packet(attack_packet);

                        entity_animators[local_player_id].trigger_attack();

                        attack_cooldown = 0.5f; 
                        block_action_cooldown = 0.2f;
                    }
                } else if (block_hit) {
                    uint8_t broken_block = block_hit->block_id;

                    Packet packet(PacketType::BlockModify);
                    packet.write<int32_t>(block_hit->voxel_pos.x);
                    packet.write<int32_t>(block_hit->voxel_pos.y);
                    packet.write<int32_t>(block_hit->voxel_pos.z);
                    packet.write<uint8_t>(0); 
                    server_conn->send_packet(packet);
                    block_action_cooldown = 0.2f;
                }
            } else if (mouse->buttons[GLFW_MOUSE_BUTTON_2].down) { 
                if (block_hit && hit_entity_id == static_cast<EntityId>(-1)) {
                    if (player.has<InventoryComponent>()) {
                        auto &inv = player.get<InventoryComponent>();
                        const auto &active = inv.active_item();

                        if (active.id != 0 && active.count > 0) {
                            glm::ivec3 target_pos = block_hit->voxel_pos + block_hit->normal;

                            Packet packet(PacketType::BlockModify);
                            packet.write<int32_t>(target_pos.x);
                            packet.write<int32_t>(target_pos.y);
                            packet.write<int32_t>(target_pos.z);
                            packet.write<uint8_t>(active.id);
                            server_conn->send_packet(packet); 
                            block_action_cooldown = 0.2f;
                        }
                    }
                }
            }
        }
    }
}

struct ImUV {
    ImVec2 uv0;
    ImVec2 uv1;
};

static ImUV get_block_gui_uvs(uint32_t tex_idx) {
    constexpr float UV_TILE_SIZE = 1.0f / 16.0f;

    uint32_t col = tex_idx % 16;
    uint32_t row = tex_idx / 16;

    float u0 = col * UV_TILE_SIZE;
    float u1 = (col + 1) * UV_TILE_SIZE;

    float v0 = 1.0f - row * UV_TILE_SIZE;
    float v1 = 1.0f - (row + 1) * UV_TILE_SIZE;

    return { ImVec2(u0, v0), ImVec2(u1, v1) };
}

static bool draw_inventory_slot(
    const char* str_id,
    const ItemStack &slot,
    bool is_selected,
    ImTextureID atlas_tex_id
) {
    ImGui::PushID(str_id);

    if (is_selected) {
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1.0f, 0.8f, 0.2f, 1.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 2.0f);
    }

    ImVec2 image_size(32.0f, 32.0f);
    bool clicked = false;

    if (slot.id != 0 && global.blocks[slot.id] != nullptr) {
        uint32_t tex_idx = global.blocks[slot.id]->texture_faces[0];
        ImUV uvs = get_block_gui_uvs(tex_idx);

        clicked = ImGui::ImageButton(
            str_id,
            atlas_tex_id,
            image_size,
            uvs.uv0,
            uvs.uv1,
            ImVec4(0.15f, 0.15f, 0.15f, 0.6f), 
            ImVec4(1.0f, 1.0f, 1.0f, 1.0f)   
        );

        if (slot.count > 1) {
            ImVec2 rect_max = ImGui::GetItemRectMax();
            std::string count_str = std::to_string(slot.count);
            ImVec2 text_size = ImGui::CalcTextSize(count_str.c_str());
            ImVec2 text_pos = ImVec2(rect_max.x - text_size.x - 4.0f, rect_max.y - text_size.y - 2.0f);

            ImGui::GetWindowDrawList()->AddText(
                ImVec2(text_pos.x + 1.0f, text_pos.y + 1.0f), 
                IM_COL32(0, 0, 0, 255), 
                count_str.c_str()
            );
            ImGui::GetWindowDrawList()->AddText(
                text_pos, 
                IM_COL32(255, 255, 255, 255), 
                count_str.c_str()
            );
        }
    } else {
        clicked = ImGui::Button("", ImVec2(40.0f, 40.0f));
    }

    if (ImGui::IsItemHovered() && slot.id != 0 && global.blocks[slot.id] != nullptr) {
        ImGui::SetTooltip("Block ID: %d\nCount: %d", slot.id, slot.count);
    }

    if (is_selected) {
        ImGui::PopStyleVar();
        ImGui::PopStyleColor();
    }

    ImGui::PopID();
    return clicked;
}

void StateGame::render_ui() {
    glUseProgram(0);
    glActiveTexture(GL_TEXTURE0);

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImGuiIO &io = ImGui::GetIO();

    glm::mat4 projview = camera->get_projection() * camera->get_view();
    ImGuiWindowFlags name_flags = ImGuiWindowFlags_NoDecoration | 
        ImGuiWindowFlags_AlwaysAutoResize | 
        ImGuiWindowFlags_NoMove | 
        ImGuiWindowFlags_NoSavedSettings | 
        ImGuiWindowFlags_NoFocusOnAppearing | 
        ImGuiWindowFlags_NoNav |
        ImGuiWindowFlags_NoBackground;

    for (std::size_t i = 0; i < global.ecs->size; i++) {
        EntityId current_id = static_cast<EntityId>(i);
        if (has_spawned && current_id == local_player_id) continue;

        ECS::Object obj { global.ecs.get(), current_id };
        if (!obj.is_valid() || !obj.has<TransformComponent>() || !obj.has<NameComponent>()) continue;

        auto &trans = obj.get<TransformComponent>();
        std::string name = obj.get<NameComponent>().name;

        glm::vec3 world_pos = trans.position + glm::vec3(0.0f, 2.2f, 0.0f);

        glm::vec4 clip_space = projview * glm::vec4(world_pos, 1.0f);
        if (clip_space.w <= 0.0f) continue; 

        glm::vec3 ndc = glm::vec3(clip_space) / clip_space.w;
        if (ndc.z < -1.0f || ndc.z > 1.0f) continue; 

        float screen_x = (ndc.x + 1.0f) * 0.5f * io.DisplaySize.x;
        float screen_y = (1.0f - ndc.y) * 0.5f * io.DisplaySize.y;

        ImGui::SetNextWindowPos(ImVec2(screen_x, screen_y), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        if (ImGui::Begin(("name_tag_" + std::to_string(i)).c_str(), nullptr, name_flags)) {
            ImVec2 text_size = ImGui::CalcTextSize(name.c_str());
            
            ImGui::GetWindowDrawList()->AddRectFilled(
                ImVec2(-4.0f, -2.0f), 
                ImVec2(text_size.x + 4.0f, text_size.y + 2.0f), 
                IM_COL32(0, 0, 0, 100), 
                3.0f
            );
            ImGui::Text("%s", name.c_str());
        }
        ImGui::End();
    }

    if (player.has<HealthComponent>()) {
        auto &health_comp = player.get<HealthComponent>();
        
        float hotbar_width = HOTBAR_SIZE * 48.0f + 30.0f;
        ImGui::SetNextWindowPos(ImVec2((io.DisplaySize.x - hotbar_width) * 0.5f, io.DisplaySize.y - 105.0f), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(hotbar_width, 40.0f));

        ImGuiWindowFlags health_flags = ImGuiWindowFlags_NoDecoration | 
            ImGuiWindowFlags_AlwaysAutoResize | 
            ImGuiWindowFlags_NoMove | 
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoBackground;

        if (ImGui::Begin("Health HUD", nullptr, health_flags)) {
            if (global.heart_texture) {
                ImTextureID heart_tex_id = static_cast<ImTextureID>(static_cast<intptr_t>(global.heart_texture->get_handle()));
                int total_hearts = health_comp.max_health / 2; 
                int current_hp = health_comp.health;
                ImVec2 heart_size(24.0f, 40.0f);

                for (int i = 0; i < total_hearts; i++) {
                    if (i > 0) ImGui::SameLine(0.0f, 4.0f);

                    ImVec2 uv0, uv1;
                    if (current_hp >= (i + 1) * 2) {
                        uv0 = ImVec2(0.0f, 1.0f);
                        uv1 = ImVec2(1.0f / 3.0f, 0.0f);
                    } else if (current_hp == i * 2 + 1) {
                        uv0 = ImVec2(1.0f / 3.0f, 1.0f);
                        uv1 = ImVec2(2.0f / 3.0f, 0.0f);
                    } else {
                        uv0 = ImVec2(2.0f / 3.0f, 1.0f);
                        uv1 = ImVec2(1.0f, 0.0f);
                    }

                    ImGui::PushID(i);
                    ImGui::Image(heart_tex_id, heart_size, uv0, uv1);
                    ImGui::PopID();
                }
            }
        }
        ImGui::End();
    }

    if (player.has<InventoryComponent>()) {
        auto &inv = player.get<InventoryComponent>();

        ImTextureID atlas_tex_id = 0;
        if (global.texture) {
            atlas_tex_id = static_cast<ImTextureID>(
                static_cast<intptr_t>(global.texture->get_handle()));
        }

        float hotbar_width = HOTBAR_SIZE * 48.0f + 30.0f;
        ImGui::SetNextWindowPos(ImVec2((io.DisplaySize.x - hotbar_width) * 0.5f, io.DisplaySize.y - 70.0f), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(hotbar_width, 64.0f));

        ImGuiWindowFlags hud_flags = ImGuiWindowFlags_NoDecoration | 
            ImGuiWindowFlags_AlwaysAutoResize | 
            ImGuiWindowFlags_NoMove | 
            ImGuiWindowFlags_NoSavedSettings;

        if (ImGui::Begin("Hotbar HUD", nullptr, hud_flags)) {
            for (std::size_t i = 0; i < HOTBAR_SIZE; ++i) {
                if (i > 0) ImGui::SameLine();

                std::string slot_id = "hb_" + std::to_string(i);
                if (draw_inventory_slot(slot_id.c_str(), inv.slots[i], inv.selected_slot == i, atlas_tex_id)) {
                    inv.selected_slot = static_cast<uint8_t>(i);
                }
            }
        }
        ImGui::End();

        if (show_inventory) {
            static int dragged_slot = -1;

            ImGui::SetNextWindowPos(ImVec2((io.DisplaySize.x - 490.0f) * 0.5f, (io.DisplaySize.y - 360.0f) * 0.5f), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(490.0f, 360.0f));

            if (ImGui::Begin("Player Inventory", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse)) {
                ImGui::Text("Main Inventory");
                ImGui::Separator();

                constexpr int COLUMNS = 9;
                for (std::size_t i = HOTBAR_SIZE; i < INVENTORY_SIZE; ++i) {
                    int grid_index = static_cast<int>(i - HOTBAR_SIZE);
                    if (grid_index % COLUMNS != 0) ImGui::SameLine();

                    std::string slot_id = "inv_" + std::to_string(i);
                    bool is_dragged = (dragged_slot == static_cast<int>(i));

                    if (draw_inventory_slot(slot_id.c_str(), inv.slots[i], is_dragged, atlas_tex_id)) {
                        if (dragged_slot == -1) {
                            if (inv.slots[i].id != 0) dragged_slot = static_cast<int>(i);
                        } else {
                            inv.swap_slots(static_cast<std::size_t>(dragged_slot), i);
                            dragged_slot = -1;
                        }
                    }
                }

                ImGui::Spacing();
                ImGui::Text("Hotbar Quick-Move");
                ImGui::Separator();

                for (std::size_t i = 0; i < HOTBAR_SIZE; ++i) {
                    if (i > 0) ImGui::SameLine();

                    std::string slot_id = "inv_hb_" + std::to_string(i);
                    bool is_dragged = (dragged_slot == static_cast<int>(i));

                    if (draw_inventory_slot(slot_id.c_str(), inv.slots[i], is_dragged, atlas_tex_id)) {
                        if (dragged_slot == -1) {
                            if (inv.slots[i].id != 0) dragged_slot = static_cast<int>(i);
                        } else {
                            inv.swap_slots(static_cast<std::size_t>(dragged_slot), i);

                            auto inv_bytes = inv.serialize_inventory();
                            Packet sync_packet(PacketType::InventorySync);
                            sync_packet.write<uint16_t>(static_cast<uint16_t>(inv_bytes.size()));
                            for (uint8_t byte : inv_bytes) {
                                sync_packet.write<uint8_t>(byte);
                            }
                            server_conn->send_packet(sync_packet);

                            dragged_slot = -1;
                        }
                    }                
                }

                if (dragged_slot != -1) {
                    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "Slot %d selected. Click another slot to swap.", dragged_slot);
                }
            }
            ImGui::End();
        }
    }

    ImGui::SetNextWindowPos(ImVec2(10.0f, 350.0f), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.35f); 

    ImGuiWindowFlags window_flags = 
        ImGuiWindowFlags_NoDecoration | 
        ImGuiWindowFlags_AlwaysAutoResize | 
        ImGuiWindowFlags_NoSavedSettings | 
        ImGuiWindowFlags_NoFocusOnAppearing | 
        ImGuiWindowFlags_NoNav |
        ImGuiWindowFlags_NoMove;

    if (ImGui::Begin("Performance Overlay", nullptr, window_flags)) {
        ImGui::Text("FPS: %llu", global.window->fps);
        ImGui::Text("TPS: %llu", global.window->tps);
    }
    ImGui::End();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void StateGame::destroy() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    if (global.world_files) {
        global.world_files->write();
    }

    if (server_conn && server_conn->is_open() && has_spawned) {
        Packet despawn_packet(PacketType::EntityDespawn);
        despawn_packet.write<uint32_t>(local_player_id);
        server_conn->send_packet(despawn_packet);

        global.network->update();
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        server_conn->close();
    }
}
