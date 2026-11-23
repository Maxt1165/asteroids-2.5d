#pragma once

#include <algorithm>
#include <cmath>
#include "math/mat4.hpp"
#include "math/vec.hpp"

namespace ast {

// ============================================================================
// Camera — Controlador de Cámara Libre 3D
// ============================================================================
// Cumple con el GDD:
// - Movimiento en los 3 ejes (+X der, +Y adelante, +Z arriba).
// - Orientacion independiente por Pitch (cabeceo) y Yaw (guiñada).
// - Provee matrices View, Projection y ViewProjection combinada.

class Camera {
public:
    Camera(float fovRad = degToRad(60.0f), float aspect = 16.0f / 9.0f,
           float nearPlane = 0.1f, float farPlane = 1000.0f) noexcept
        : fov_(fovRad), aspect_(aspect), near_(nearPlane), far_(farPlane) {
        updateVectors();
        updateProjection();
    }

    // --- Posicion y Movimiento ---
    [[nodiscard]] const Vec3& position() const noexcept { return pos_; }
    void setPosition(const Vec3& p) noexcept { pos_ = p; viewDirty_ = true; }

    // Mueve la camara en ejes locales (delante/atras, derecha/izquierda, arriba/abajo)
    void moveLocal(const Vec3& delta) noexcept {
        pos_ += right_ * delta.x;
        pos_ += forward_ * delta.y;
        pos_ += up_ * delta.z;
        viewDirty_ = true;
    }

    // Mueve la camara en ejes globales absolutos del mundo
    void moveWorld(const Vec3& delta) noexcept {
        pos_ += delta;
        viewDirty_ = true;
    }

    // --- Orientacion por Mouse / Entrada (Yaw y Pitch) ---
    // Limita el pitch para evitar invertir la camara (gimbal lock en los polos)
    void rotate(float deltaYaw, float deltaPitch) noexcept {
        yaw_ += deltaYaw;
        pitch_ = std::clamp(pitch_ + deltaPitch, degToRad(-89.0f), degToRad(89.0f));
        updateVectors();
        viewDirty_ = true;
    }

    void setOrientation(float yaw, float pitch) noexcept {
        yaw_ = yaw;
        pitch_ = std::clamp(pitch, degToRad(-89.0f), degToRad(89.0f));
        updateVectors();
        viewDirty_ = true;
    }

    // Apunta la camara hacia un punto especifico del mundo
    void lookAtTarget(const Vec3& target) noexcept {
        const Vec3 dir = normalize(target - pos_);
        // En nuestro sistema: +X derecha, +Y adelante, +Z arriba
        yaw_ = std::atan2(dir.x, dir.y);
        pitch_ = std::asin(std::clamp(dir.z, -1.0f, 1.0f));
        updateVectors();
        viewDirty_ = true;
    }

    // --- Vectores directores ---
    [[nodiscard]] const Vec3& forward() const noexcept { return forward_; }
    [[nodiscard]] const Vec3& right() const noexcept { return right_; }
    [[nodiscard]] const Vec3& up() const noexcept { return up_; }

    // --- Matrices de Vista y Proyeccion ---
    [[nodiscard]] const Mat4& viewMatrix() const noexcept {
        if (viewDirty_) {
            view_ = lookAt(pos_, pos_ + forward_, up_);
            viewDirty_ = false;
        }
        return view_;
    }

    [[nodiscard]] const Mat4& projectionMatrix() const noexcept {
        return proj_;
    }

    [[nodiscard]] Mat4 viewProjectionMatrix() const noexcept {
        return projectionMatrix() * viewMatrix();
    }

    void setPerspective(float fovRad, float aspect, float nearPlane, float farPlane) noexcept {
        fov_ = fovRad;
        aspect_ = aspect;
        near_ = nearPlane;
        far_ = farPlane;
        updateProjection();
    }

    void setAspect(float aspect) noexcept {
        aspect_ = aspect;
        updateProjection();
    }

private:
    void updateVectors() noexcept {
        // En coordenadas del motor: +Y adelante, +Z arriba, +X derecha
        const float cosPitch = std::cos(pitch_);
        forward_.x = std::sin(yaw_) * cosPitch;
        forward_.y = std::cos(yaw_) * cosPitch;
        forward_.z = std::sin(pitch_);
        forward_ = normalize(forward_);

        // Eje global arriba: Z+
        const Vec3 worldUp{0.0f, 0.0f, 1.0f};
        right_ = normalize(cross(forward_, worldUp));
        up_ = cross(right_, forward_);
    }

    void updateProjection() noexcept {
        proj_ = perspective(fov_, aspect_, near_, far_);
    }

    Vec3 pos_{0.0f, 0.0f, 0.0f};
    float yaw_{0.0f};    // rotacion horizontal (rad)
    float pitch_{0.0f};  // inclinacion vertical (rad)

    Vec3 forward_{0.0f, 1.0f, 0.0f};
    Vec3 right_{1.0f, 0.0f, 0.0f};
    Vec3 up_{0.0f, 0.0f, 1.0f};

    float fov_;
    float aspect_;
    float near_;
    float far_;

    mutable Mat4 view_{};
    mutable bool viewDirty_{true};
    Mat4 proj_{};
};

}  // namespace ast
