#pragma once

#include <algorithm>
#include <cmath>
#include "math/mat4.hpp"
#include "math/vec.hpp"

namespace ast {

// ============================================================================
// Camera — Controlador de Camara Libre 3D
// ============================================================================
// Implementa el movimiento de camara libre descrito en el GDD (seccion 3.1):
//   - Control de Yaw (giro horizontal, eje Z) y Pitch (cabeceo, eje X).
//   - El mouse orienta la camara de forma independiente al movimiento de la nave.
//   - Provee matrices View, Projection y ViewProjection para el pipeline.
// Coordenadas del motor: +X derecha, +Y adelante, +Z arriba.

class Camera {
public:
    // fovRad: campo de vision vertical en radianes (ej: degToRad(60))
    // aspect: relacion ancho/alto de pantalla (ej: 800.0f/600.0f)
    Camera(float fovRad = degToRad(60.0f),
           float aspect  = 16.0f / 9.0f,
           float nearP   = 0.1f,
           float farP    = 1000.0f) noexcept
        : fov_(fovRad), aspect_(aspect), near_(nearP), far_(farP)
    {
        rebuildVectors();
        proj_ = perspective(fov_, aspect_, near_, far_);
    }

    // -------------------------------------------------------------------------
    // Posicion
    // -------------------------------------------------------------------------
    [[nodiscard]] const Vec3& position() const noexcept { return pos_; }

    void setPosition(const Vec3& p) noexcept {
        pos_ = p;
        viewDirty_ = true;
    }

    // Modo camara acoplada a entidad (ej. nave): sigue la posicion del objetivo
    // manteniendo yaw_ y pitch_ totalmente libres para el control del raton.
    // - distance == 0 y pivotOffset == {0,0,0}: vista desde cabina.
    // - distance > 0: orbita libre detras de la direccion actual del raton.
    // - smoothing > 0 (y dt > 0): seguimiento suavizado exponencial.
    void followTarget(
        const Vec3& targetPos,
        float distance = 12.0f,
        const Vec3& pivotOffset = Vec3{0.0f, 0.0f, 1.5f},
        float smoothing = 0.0f,
        float dt = 0.0f) noexcept
    {
        const Vec3 desiredPos = (targetPos + pivotOffset) - (forward_ * distance);
        if (smoothing <= 0.0f) {
            pos_ = desiredPos;
            viewDirty_ = true;
            return;
        }
        if (dt <= 0.0f) {
            return;
        }
        const float alpha = 1.0f - std::exp(-smoothing * dt);
        pos_ = lerp(pos_, desiredPos, alpha);
        viewDirty_ = true;
    }

    // Desplazamiento en ejes locales de la camara:
    //   delta.x -> derecha/izquierda  (eje right_)
    //   delta.y -> adelante/atras      (eje forward_)
    //   delta.z -> arriba/abajo        (eje up_)
    void moveLocal(const Vec3& delta) noexcept {
        pos_ += right_   * delta.x;
        pos_ += forward_ * delta.y;
        pos_ += up_      * delta.z;
        viewDirty_ = true;
    }

    // Desplazamiento en ejes absolutos del mundo.
    void moveWorld(const Vec3& delta) noexcept {
        pos_ += delta;
        viewDirty_ = true;
    }

    // -------------------------------------------------------------------------
    // Orientacion (Mouse / Entrada)
    // -------------------------------------------------------------------------
    // Acumula variaciones de yaw y pitch recibidas del mouse cada fotograma.
    // El pitch se limita a [-89°, +89°] para evitar voltear la camara.
    void rotate(float deltaYaw, float deltaPitch) noexcept {
        yaw_   += deltaYaw;
        pitch_  = std::clamp(pitch_ + deltaPitch,
                             degToRad(-89.0f), degToRad(89.0f));
        rebuildVectors();
        viewDirty_ = true;
    }

    void setOrientation(float yaw, float pitch) noexcept {
        yaw_   = yaw;
        pitch_ = std::clamp(pitch, degToRad(-89.0f), degToRad(89.0f));
        rebuildVectors();
        viewDirty_ = true;
    }

    // Apunta la camara hacia un punto del mundo (util para camara de seguimiento).
    void lookAtTarget(const Vec3& target) noexcept {
        const Vec3 dir = normalize(target - pos_);
        // En +Y adelante, +Z arriba: yaw es el angulo en XY, pitch es la inclinacion en Z
        yaw_   = std::atan2(dir.x, dir.y);
        pitch_ = std::asin(std::clamp(dir.z, -1.0f, 1.0f));
        rebuildVectors();
        viewDirty_ = true;
    }

    // -------------------------------------------------------------------------
    // Vectores directores locales de la camara
    // -------------------------------------------------------------------------
    [[nodiscard]] const Vec3& forward() const noexcept { return forward_; }
    [[nodiscard]] const Vec3& right()   const noexcept { return right_;   }
    [[nodiscard]] const Vec3& up()      const noexcept { return up_;      }
    [[nodiscard]] float yaw()           const noexcept { return yaw_;     }
    [[nodiscard]] float pitch()         const noexcept { return pitch_;   }
    [[nodiscard]] float fov()           const noexcept { return fov_;     }
    [[nodiscard]] float aspect()        const noexcept { return aspect_;  }
    [[nodiscard]] float nearPlane()     const noexcept { return near_;    }
    [[nodiscard]] float farPlane()      const noexcept { return far_;     }

    // -------------------------------------------------------------------------
    // Matrices
    // -------------------------------------------------------------------------
    [[nodiscard]] const Mat4& viewMatrix() const noexcept {
        if (viewDirty_) {
            view_      = lookAt(pos_, pos_ + forward_, up_);
            viewDirty_ = false;
        }
        return view_;
    }

    [[nodiscard]] const Mat4& projectionMatrix() const noexcept {
        return proj_;
    }

    // Producto P * V listo para multiplicar por la matrix Model de cada objeto.
    [[nodiscard]] Mat4 viewProjectionMatrix() const noexcept {
        return projectionMatrix() * viewMatrix();
    }

    // Reconfigura la proyeccion (p.ej. al cambiar el tamaño de ventana).
    void setPerspective(float fovRad, float aspect, float nearP, float farP) noexcept {
        fov_    = fovRad;
        aspect_ = aspect;
        near_   = nearP;
        far_    = farP;
        proj_   = perspective(fov_, aspect_, near_, far_);
    }

    void setAspect(float aspect) noexcept {
        aspect_ = aspect;
        proj_   = perspective(fov_, aspect_, near_, far_);
    }

private:
    // Recalcula forward_, right_ y up_ a partir de yaw_ y pitch_.
    // Sistema del motor: +X derecha, +Y adelante, +Z arriba.
    void rebuildVectors() noexcept {
        const float cp = std::cos(pitch_);
        forward_.x = std::sin(yaw_) * cp;
        forward_.y = std::cos(yaw_) * cp;
        forward_.z = std::sin(pitch_);
        forward_   = normalize(forward_);

        const Vec3 worldUp{0.0f, 0.0f, 1.0f};
        right_  = normalize(cross(forward_, worldUp));
        up_     = cross(right_, forward_);
    }

    Vec3  pos_{0.0f, 0.0f, 0.0f};
    float yaw_{0.0f};    // rotacion horizontal en radianes
    float pitch_{0.0f};  // inclinacion vertical en radianes

    Vec3 forward_{0.0f, 1.0f, 0.0f};
    Vec3 right_  {1.0f, 0.0f, 0.0f};
    Vec3 up_     {0.0f, 0.0f, 1.0f};

    float fov_;
    float aspect_;
    float near_;
    float far_;

    mutable Mat4 view_{};
    mutable bool viewDirty_{true};
    Mat4 proj_{};
};

}  // namespace ast

// Responsable: Christian | Agente: Antigravity | Fecha: 2026-11-30
