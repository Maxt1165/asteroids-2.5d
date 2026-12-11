#include <cassert>
#include <cmath>
#include <iostream>

#include "math/camera.hpp"
#include "math/clipping.hpp"
#include "math/frustum.hpp"
#include "math/mat4.hpp"
#include "math/ship_orientation.hpp"
#include "math/vec.hpp"

namespace {

constexpr float kEps = 1e-4f;

bool approxEqual(float a, float b, float eps = kEps) noexcept {
    return std::fabs(a - b) <= eps;
}

bool approxVec3(const ast::Vec3& a, const ast::Vec3& b, float eps = kEps) noexcept {
    return approxEqual(a.x, b.x, eps) &&
           approxEqual(a.y, b.y, eps) &&
           approxEqual(a.z, b.z, eps);
}

bool approxVec4(const ast::Vec4& a, const ast::Vec4& b, float eps = kEps) noexcept {
    return approxEqual(a.x, b.x, eps) &&
           approxEqual(a.y, b.y, eps) &&
           approxEqual(a.z, b.z, eps) &&
           approxEqual(a.w, b.w, eps);
}

void testTransform() {
    // Escala x2 -> Rotacion +90 deg en Z -> Traslacion (10, 5, -3)
    const ast::Transform tf{
        .position = {10.0f, 5.0f, -3.0f},
        .rotation = {0.0f, 0.0f, ast::kPi * 0.5f},  // rotX (pitch), rotY (roll), rotZ (yaw)
        .scale    = {2.0f, 3.0f, 4.0f}
    };
    const ast::Mat4 m = tf.toMatrix();

    // Punto local (1, 0, 0): escala -> (2,0,0), Rz(+90) -> (0,2,0), T -> (10, 7, -3)
    const ast::Vec4 pMundo = m * ast::Vec4{1.0f, 0.0f, 0.0f, 1.0f};
    assert(approxVec4(pMundo, ast::Vec4{10.0f, 7.0f, -3.0f, 1.0f}));

    // Direccion (w=0) no debe ser afectada por la traslacion
    const ast::Vec4 dMundo = m * ast::Vec4{1.0f, 0.0f, 0.0f, 0.0f};
    assert(approxVec4(dMundo, ast::Vec4{0.0f, 2.0f, 0.0f, 0.0f}));

    // Transpuesta de rotacion pura debe ser su inversa
    const ast::Mat4 r = ast::Rx(0.4f) * ast::Rz(0.7f);
    const ast::Mat4 id = r * ast::transpose(r);
    assert(approxVec4(id * ast::Vec4{1.0f, 2.0f, 3.0f, 1.0f},
                      ast::Vec4{1.0f, 2.0f, 3.0f, 1.0f}));
}

void testShipOrientation() {
    // 1. Orientacion neutra (yaw=0, pitch=0): +X der, +Y adelante, +Z arriba
    const ast::ShipOrientation neutral = ast::ShipOrientation::fromYawPitch(0.0f, 0.0f);
    assert(approxVec3(neutral.forward, ast::Vec3{0.0f, 1.0f, 0.0f}));
    assert(approxVec3(neutral.right,   ast::Vec3{1.0f, 0.0f, 0.0f}));
    assert(approxVec3(neutral.up,      ast::Vec3{0.0f, 0.0f, 1.0f}));

    // 2. Giro +90 deg en yaw: proa apunta a +X, ala derecha apunta a -Y
    const ast::ShipOrientation turned = ast::ShipOrientation::fromYawPitch(ast::kPi * 0.5f, 0.0f);
    assert(approxVec3(turned.forward, ast::Vec3{1.0f,  0.0f, 0.0f}));
    assert(approxVec3(turned.right,   ast::Vec3{0.0f, -1.0f, 0.0f}));
    assert(approxVec3(turned.up,      ast::Vec3{0.0f,  0.0f, 1.0f}));

    // 3. Ortonormalidad y mano derecha en inclinacion arbitraria
    const ast::ShipOrientation tilted = ast::ShipOrientation::fromYawPitch(0.65f, 0.45f);
    assert(approxEqual(ast::magnitude(tilted.forward), 1.0f));
    assert(approxEqual(ast::magnitude(tilted.right),   1.0f));
    assert(approxEqual(ast::magnitude(tilted.up),      1.0f));
    assert(approxEqual(ast::dot(tilted.forward, tilted.right), 0.0f));
    assert(approxEqual(ast::dot(tilted.forward, tilted.up),    0.0f));
    assert(approxEqual(ast::dot(tilted.right,   tilted.up),    0.0f));
    assert(approxVec3(ast::cross(tilted.right, tilted.forward), tilted.up));

    // 4. Consistencia entre matriz 4x4 y localToWorldPoint (torretas en (+-2.50, 2.09, 0.43))
    const ast::Vec3 shipPos{12.0f, -4.0f, 3.0f};
    const ast::Vec3 turretLocal{2.50f, 2.09f, 0.43f};
    const ast::Vec3 turretA = tilted.localToWorldPoint(shipPos, turretLocal);
    const ast::Vec3 turretB = ast::toVec3(tilted.toModelMatrix(shipPos) * ast::toVec4(turretLocal, 1.0f));
    assert(approxVec3(turretA, turretB));

    // 5. Sin singularidad en los polos (pitch = +-90 deg)
    const ast::ShipOrientation pole = ast::ShipOrientation::fromYawPitch(0.0f, ast::kPi * 0.5f);
    assert(approxVec3(pole.forward, ast::Vec3{0.0f,  0.0f, 1.0f}));
    assert(approxVec3(pole.right,   ast::Vec3{1.0f,  0.0f, 0.0f}));
    assert(approxVec3(pole.up,      ast::Vec3{0.0f, -1.0f, 0.0f}));
}

void testCamera() {
    ast::Camera cam(ast::degToRad(60.0f), 16.0f / 9.0f, 1.0f, 100.0f);

    // 1. Limite de pitch en +-89 deg para evitar inversion
    cam.rotate(0.0f, ast::degToRad(200.0f));
    assert(approxEqual(cam.pitch(), ast::degToRad(89.0f)));
    cam.rotate(0.0f, ast::degToRad(-400.0f));
    assert(approxEqual(cam.pitch(), ast::degToRad(-89.0f)));

    // 2. lookAtTarget
    cam.setPosition(ast::Vec3{0.0f, 0.0f, 0.0f});
    cam.lookAtTarget(ast::Vec3{0.0f, 10.0f, 0.0f});
    assert(approxVec3(cam.forward(), ast::Vec3{0.0f, 1.0f, 0.0f}));

    // 3. followTarget instantaneo manteniendo orientacion libre independiente
    cam.setOrientation(ast::degToRad(90.0f), 0.0f);  // mouse mirando hacia +X
    const ast::Vec3 shipPos{10.0f, 20.0f, 5.0f};
    const ast::Vec3 pivotOffset{0.0f, 0.0f, 2.0f};
    cam.followTarget(shipPos, 10.0f, pivotOffset);
    // Debe colocarse en (shipPos + pivotOffset) - forward * 10 = (0, 20, 7)
    assert(approxVec3(cam.position(), ast::Vec3{0.0f, 20.0f, 7.0f}));
    // La orientacion del mouse NO debe haberse alterado
    assert(approxVec3(cam.forward(), ast::Vec3{1.0f, 0.0f, 0.0f}));

    // 4. followTarget suavizado debe acercarse sin pasarse
    const ast::Vec3 newShipPos{30.0f, 20.0f, 5.0f};  // destino = (20, 20, 7)
    cam.followTarget(newShipPos, 10.0f, pivotOffset, 5.0f, 0.1f);
    assert(cam.position().x > 0.0f && cam.position().x < 20.0f);

    // 5. Proyeccion de punto frente a la camara al centro de pantalla
    cam.setPosition(ast::Vec3{0.0f, 0.0f, 0.0f});
    cam.lookAtTarget(ast::Vec3{0.0f, 10.0f, 0.0f});
    const ast::Vec4 clipCenter = cam.viewProjectionMatrix() * ast::Vec4{0.0f, 10.0f, 0.0f, 1.0f};
    const ast::ScreenVertex sv = ast::clipToScreen(ast::ClipVertex{clipCenter, {}, {}}, 800, 600);
    assert(approxEqual(sv.x, 400.0f, 0.01f));
    assert(approxEqual(sv.y, 300.0f, 0.01f));
    assert(sv.z > 0.0f && sv.z < 1.0f);
}

void testClipping() {
    const auto makeV = [](float x, float y, float z, float w, float u = 0.0f, float v = 0.0f) {
        return ast::ClipVertex{
            ast::Vec4{x, y, z, w},
            ast::Vec3{0.0f, -1.0f, 0.0f},
            ast::Vec2{u, v}
        };
    };

    ast::ClipVertex out[6];

    // 1. 0 vertices dentro -> 0 triangulos
    assert(ast::clipTriangleNear(
        makeV(0, 0, -1, -1),
        makeV(1, 0, -2, -2),
        makeV(0, 1, -3, -3),
        out, 0.5f) == 0);

    // 2. 3 vertices dentro -> 1 triangulo intacto
    assert(ast::clipTriangleNear(
        makeV(-1, -1, 1, 2),
        makeV( 1, -1, 1, 2),
        makeV( 0,  1, 1, 2),
        out, 0.5f) == 1);

    // 3. 1 vertice dentro (v2), 2 fuera (v0, v1) -> 1 triangulo recortado con orden CCW conservado
    const ast::ClipVertex v0 = makeV(-2.0f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f);
    const ast::ClipVertex v1 = makeV( 2.0f, 0.0f, -1.0f, -1.0f, 1.0f, 0.0f);
    const ast::ClipVertex v2 = makeV( 0.0f, 2.0f,  1.0f,  3.0f, 0.5f, 1.0f);
    const int n1 = ast::clipTriangleNear(v0, v1, v2, out, 1.0f);
    assert(n1 == 1);
    assert(approxEqual(out[0].position.w, 3.0f));
    assert(approxEqual(out[1].position.w, 1.0f));
    assert(approxEqual(out[2].position.w, 1.0f));
    // Comprobar orden CCW en XY (area positiva)
    const float area1 = (out[1].position.x - out[0].position.x) * (out[2].position.y - out[0].position.y) -
                        (out[1].position.y - out[0].position.y) * (out[2].position.x - out[0].position.x);
    assert(area1 > 0.0f);

    // 4. 2 vertices dentro (a0, a1), 1 fuera (a2) -> 2 triangulos con orden CCW conservado
    const ast::ClipVertex a0 = makeV(-2.0f, 0.0f,  1.0f,  3.0f);
    const ast::ClipVertex a1 = makeV( 2.0f, 0.0f,  1.0f,  3.0f);
    const ast::ClipVertex a2 = makeV( 0.0f, 2.0f, -1.0f, -1.0f);
    const int n2 = ast::clipTriangleNear(a0, a1, a2, out, 1.0f);
    assert(n2 == 2);
    for (int t = 0; t < 2; ++t) {
        const auto& p0 = out[t * 3 + 0].position;
        const auto& p1 = out[t * 3 + 1].position;
        const auto& p2 = out[t * 3 + 2].position;
        assert(p0.w >= 1.0f - kEps && p1.w >= 1.0f - kEps && p2.w >= 1.0f - kEps);
        const float area = (p1.x - p0.x) * (p2.y - p0.y) - (p1.y - p0.y) * (p2.x - p0.x);
        assert(area > 0.0f);
    }
}

void testFrustum() {
    // Camara en el origen mirando hacia +Y, FOV 90 deg, aspect 1:1, near = 2, far = 20
    ast::Camera cam(ast::degToRad(90.0f), 1.0f, 2.0f, 20.0f);
    cam.setPosition(ast::Vec3{0.0f, 0.0f, 0.0f});
    cam.lookAtTarget(ast::Vec3{0.0f, 10.0f, 0.0f});

    const ast::Frustum fr = ast::Frustum::fromCamera(cam);

    // Verificar normalizacion de los 6 planos
    for (const ast::Plane& p : fr.planes) {
        assert(approxEqual(ast::magnitude(p.normal), 1.0f));
    }

    // Dentro del frustum
    assert(fr.isPointInFrustum(ast::Vec3{0.0f, 10.0f, 0.0f}));
    assert(fr.isSphereInFrustum(ast::Vec3{0.0f, 10.0f, 0.0f}, 1.0f));

    // Detras de la camara / delante de near (y = 2)
    assert(!fr.isPointInFrustum(ast::Vec3{0.0f, -5.0f, 0.0f}));
    assert(!fr.isPointInFrustum(ast::Vec3{0.0f, 1.5f, 0.0f}));
    assert(!fr.isSphereInFrustum(ast::Vec3{0.0f, 0.5f, 0.0f}, 1.0f));   // max y = 1.5 < 2
    assert( fr.isSphereInFrustum(ast::Vec3{0.0f, 1.5f, 0.0f}, 1.0f));   // toca near (1.5 + 1 >= 2)

    // Mas alla de far (y = 20)
    assert(!fr.isPointInFrustum(ast::Vec3{0.0f, 20.5f, 0.0f}));
    assert(!fr.isSphereInFrustum(ast::Vec3{0.0f, 22.0f, 0.0f}, 1.5f));  // min y = 20.5 > 20
    assert( fr.isSphereInFrustum(ast::Vec3{0.0f, 21.0f, 0.0f}, 1.5f));  // toca far (21 - 1.5 <= 20)

    // Con FOV 90 y aspect 1, a distancia y = 10 el frustum llega hasta x = +-10, z = +-10
    assert( fr.isPointInFrustum(ast::Vec3{ 9.5f, 10.0f,  0.0f}));
    assert(!fr.isPointInFrustum(ast::Vec3{10.5f, 10.0f,  0.0f}));
    assert(!fr.isPointInFrustum(ast::Vec3{-10.5f, 10.0f, 0.0f}));
    assert(!fr.isPointInFrustum(ast::Vec3{ 0.0f, 10.0f,  10.5f}));
    assert(!fr.isPointInFrustum(ast::Vec3{ 0.0f, 10.0f, -10.5f}));

    // Esfera grande fuera del borde pero tocando plano derecho (distancia al plano = 10/sqrt(2) ~= 7.07 -> x = 12 esta a sqrt(2) fuera)
    assert( fr.isSphereInFrustum(ast::Vec3{12.0f, 10.0f, 0.0f}, 2.0f));
    assert(!fr.isSphereInFrustum(ast::Vec3{15.0f, 10.0f, 0.0f}, 2.0f));

    // Radio negativo invalido
    assert(!fr.isSphereInFrustum(ast::Vec3{0.0f, 10.0f, 0.0f}, -1.0f));

    // Camara rotada 90 deg hacia +X
    cam.setOrientation(ast::degToRad(90.0f), 0.0f);
    const ast::Frustum frRight = ast::Frustum::fromCamera(cam);
    assert( frRight.isPointInFrustum(ast::Vec3{10.0f, 0.0f, 0.0f}));
    assert(!frRight.isPointInFrustum(ast::Vec3{0.0f, 10.0f, 0.0f}));
}

}  // namespace

int main() {
    testTransform();
    testShipOrientation();
    testCamera();
    testClipping();
    testFrustum();

    std::cout << "[OK] Todas las pruebas unitarias del modulo math (Transform, ShipOrientation, Camera, Clipping, Frustum) superadas.\n";
    return 0;
}

// Responsable: Christian | Agente: Antigravity | Fecha: 2026-12-10
