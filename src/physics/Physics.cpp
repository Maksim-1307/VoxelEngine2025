#include "Physics.hpp"
#include "src/Engine.hpp"

void Physics::step(float deltaTime) {
    for (auto hitbox : Hitbox::hitboxes) {

        hitbox->velocity += gravity * hitbox->gravityFactor * deltaTime;

        // Slow down and stick to ground when inside leaves
        if (isInsideLeaves(hitbox->position, hitbox->halfSize)) {
            const float maxSpeed = 2.0f;
            float speed = glm::length(hitbox->velocity);
            if (speed > maxSpeed) {
                hitbox->velocity = glm::normalize(hitbox->velocity) * maxSpeed;
            }
            // hitbox->isGrounded = true;
            hitbox->isFloating = true;
        } else {
            hitbox->isFloating = false;
        }

        glm::vec3 movement = hitbox->velocity * deltaTime;
        movement = resolveCollisions(*hitbox, movement);
        hitbox->position += movement;

        float lifting = 0;

        // Push hitbox out of terrain if still colliding after movement
        if (isColliding(hitbox->position, hitbox->halfSize)) {
            const float pushStep = 0.05f;
            for (int i = 0; i < 6; i++) {
                glm::vec3 dir(0);
                if (i < 2) dir.x = (i == 0 ? 1 : -1) * pushStep;
                else if (i < 4) dir.y = (i == 2 ? 1 : -1) * pushStep;
                else dir.z = (i == 4 ? 1 : -1) * pushStep;

                glm::vec3 testPos = hitbox->position + dir;
                if (!isColliding(testPos, hitbox->halfSize)) {
                    hitbox->position = testPos;
                    break;
                }
            }
        }
    }
}

glm::vec3 Physics::resolveCollisions(Hitbox& hitbox, const glm::vec3& movement) {
    glm::vec3 result = movement;

    float lifting_x = 0.0f;
    float lifting_z = 0.0f;

    float resolved_x = resolveAxis(hitbox, result, 0, &lifting_x);
    float resolved_z = resolveAxis(hitbox, result, 2, &lifting_z);
    result.y = resolveAxis(hitbox, result, 1);

    if (!lifting_x) result.x = resolved_x;
    if (!lifting_z) result.z = resolved_z;

    float lifting = std::max(lifting_x, lifting_z);
    if (lifting) result.y += (lifting + 0.1f);

    // Binary search fallback for corner cases:
    // per-axis checks allow X and Z individually, but their combination
    // with Y pushes the hitbox corner into the terrain.
    // Search along `result` to find the nearest non-colliding position.
    // if (isColliding(hitbox.position + result, hitbox.halfSize)) {
    //     glm::vec3 safe(0);
    //     glm::vec3 unsafe = result;
    //     for (int i = 0; i < 6; i++) {
    //         glm::vec3 mid = (safe + unsafe) * 0.5f;
    //         if (isColliding(hitbox.position + mid, hitbox.halfSize)) {
    //             unsafe = mid;
    //         } else {
    //             safe = mid;
    //         }
    //     }
    //     result = safe;
    // }

    return result;
}

float Physics::resolveAxis(Hitbox& hitbox, const glm::vec3& movement, int axis, float* lifting) {
    float proposedMove = axis == 0 ? movement.x : (axis == 1 ? movement.y : movement.z);
    if (proposedMove == 0) return 0;
    
    glm::vec3 testPos = hitbox.position;
    if (axis == 0) testPos.x += proposedMove;
    else if (axis == 1) testPos.y += proposedMove;
    else testPos.z += proposedMove;
    
    if (!isColliding(testPos, hitbox.halfSize, lifting)) {
        return proposedMove;
    }

    hitbox.isGrounded = (axis == 1 && proposedMove < 0);
    
    if (axis == 0) hitbox.velocity.x = 0;
    else if (axis == 1) hitbox.velocity.y = 0;
    else hitbox.velocity.z = 0;
    
    return 0;
}

bool Physics::isColliding(const glm::vec3& center, const glm::vec3& halfSize, float* lifting) {
    glm::vec3 min = center - halfSize;
    glm::vec3 max = center + halfSize;

    float dX = (max.x - min.x) / 10;
    float dY = (max.y - min.y) / 10;
    float dZ = (max.z - min.z) / 10;

    if (lifting != nullptr) *lifting = 0.0f;

    for (float y = max.y; y >= min.y; y -= dY) {
        for (float x = min.x; x <= max.x; x += dX) {
            for (float z = min.z; z <= max.z; z += dZ) {
                if (Engine::pTerrain->get_material_at(x, y, z) == PhysicsMaterial::SOLID) {
                    return true;
                }
            }
        }
        if (lifting != nullptr) *lifting = y - min.y;
    }
    if (lifting != nullptr) *lifting = 0.0f;
    return false;
}

bool Physics::isInsideLeaves(const glm::vec3& center, const glm::vec3& halfSize) {
    glm::vec3 min = center - halfSize;
    glm::vec3 max = center + halfSize;

    float dX = (max.x - min.x) / 10;
    float dY = (max.y - min.y) / 10;
    float dZ = (max.z - min.z) / 10;

    for (float x = min.x; x <= max.x; x += dX) {
        for (float y = min.y; y <= max.y; y += dY) {
            for (float z = min.z; z <= max.z; z += dZ) {
                if (Engine::pTerrain->get_material_at(x, y, z) == PhysicsMaterial::LEAVES) return true;
            }
        }
    }

    return false;
}