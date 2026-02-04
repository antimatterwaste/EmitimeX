#include "galaxywidget.h"
#include <QTimerEvent>
#include <cmath>
#include <QDebug>

GalaxyWidget::GalaxyWidget(QWidget *parent)
    : QOpenGLWidget(parent)
    , m_shaderProgram(nullptr)
    , m_animationTimer(nullptr)
    , m_time(0.0f)
    , m_disableAnimation(false)
    , m_targetMousePos(0.5f, 0.5f)
    , m_smoothMousePos(0.5f, 0.5f)
    , m_targetMouseActive(0.0f)
    , m_smoothMouseActive(0.0f)
    , m_mouseInteractionEnabled(true)
    , m_mouseInside(false)
    , m_focal(0.5f, 0.5f)
    , m_rotation(1.0f, 0.0f)
    , m_starSpeed(0.5f)
    , m_density(1.0f)
    , m_hueShift(140.0f)
    , m_speed(1.0f)
    , m_glowIntensity(0.3f)
    , m_saturation(0.0f)
    , m_mouseRepulsion(true)
    , m_twinkleIntensity(0.3f)
    , m_rotationSpeed(0.1f)
    , m_repulsionStrength(2.0f)
    , m_autoCenterRepulsion(0.0f)
    , m_transparent(true)
{
    // 设置窗口属性
    setMinimumSize(400, 300);
    setMouseTracking(true);
    
    // 创建动画定时器
    m_animationTimer = new QTimer(this);
    connect(m_animationTimer, &QTimer::timeout, this, &GalaxyWidget::updateAnimation);
    m_animationTimer->start(16); // 约60 FPS
}

GalaxyWidget::~GalaxyWidget()
{
    makeCurrent();
    if (m_shaderProgram) {
        delete m_shaderProgram;
        m_shaderProgram = nullptr;
    }
    doneCurrent();
}

void GalaxyWidget::initializeGL()
{
    initializeOpenGLFunctions();
    
    // 启用混合（用于透明效果）
    if (m_transparent) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    } else {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    }
    
    // 创建着色器程序
    m_shaderProgram = new ShaderProgram(this);
    if (!m_shaderProgram->loadShaders()) {
        qCritical() << "Failed to load shaders";
        return;
    }
    
    // 设置默认uniform值
    m_shaderProgram->bind();
    m_shaderProgram->setFocal(m_focal);
    m_shaderProgram->setRotation(m_rotation);
    m_shaderProgram->setStarSpeed(m_starSpeed);
    m_shaderProgram->setDensity(m_density);
    m_shaderProgram->setHueShift(m_hueShift);
    m_shaderProgram->setSpeed(m_speed);
    m_shaderProgram->setMouse(m_smoothMousePos);
    m_shaderProgram->setGlowIntensity(m_glowIntensity);
    m_shaderProgram->setSaturation(m_saturation);
    m_shaderProgram->setMouseRepulsion(m_mouseRepulsion);
    m_shaderProgram->setTwinkleIntensity(m_twinkleIntensity);
    m_shaderProgram->setRotationSpeed(m_rotationSpeed);
    m_shaderProgram->setRepulsionStrength(m_repulsionStrength);
    m_shaderProgram->setMouseActiveFactor(m_smoothMouseActive);
    m_shaderProgram->setAutoCenterRepulsion(m_autoCenterRepulsion);
    m_shaderProgram->setTransparent(m_transparent);
    m_shaderProgram->release();
    
    // 设置几何体
    setupGeometry();
}

void GalaxyWidget::setupGeometry()
{
    // 直接在paintGL中绘制，不需要额外的缓冲区设置
    // 四个顶点数据（覆盖整个屏幕）
    m_vertices.resize(8);
    m_uvs.resize(8);
    
    // 顶点坐标 (-1到1)
    m_vertices[0] = -1.0f; m_vertices[1] = -1.0f;  // 左下
    m_vertices[2] =  1.0f; m_vertices[3] = -1.0f;  // 右下
    m_vertices[4] = -1.0f; m_vertices[5] =  1.0f;  // 左上
    m_vertices[6] =  1.0f; m_vertices[7] =  1.0f;  // 右上
    
    // UV坐标 (0到1)
    m_uvs[0] = 0.0f; m_uvs[1] = 0.0f;  // 左下
    m_uvs[2] = 1.0f; m_uvs[3] = 0.0f;  // 右下
    m_uvs[4] = 0.0f; m_uvs[5] = 1.0f;  // 左上
    m_uvs[6] = 1.0f; m_uvs[7] = 1.0f;  // 右上
}

void GalaxyWidget::resizeGL(int w, int h)
{
    glViewport(0, 0, w, h);
    
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        QVector3D resolution(w, h, float(w) / float(h));
        m_shaderProgram->setResolution(resolution);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT);
    
    if (!m_shaderProgram) return;
    
    // 更新uniform值
    m_shaderProgram->bind();
    m_shaderProgram->setTime(m_time);
    m_shaderProgram->setStarSpeed(m_time * m_starSpeed / 10.0f);
    m_shaderProgram->setMouse(m_smoothMousePos);
    m_shaderProgram->setMouseActiveFactor(m_smoothMouseActive);
    
    // 设置顶点属性
    int posLocation = m_shaderProgram->attributeLocation("position");
    int uvLocation = m_shaderProgram->attributeLocation("uv");
    
    glEnableVertexAttribArray(posLocation);
    glVertexAttribPointer(posLocation, 2, GL_FLOAT, GL_FALSE, 0, m_vertices.constData());
    
    glEnableVertexAttribArray(uvLocation);
    glVertexAttribPointer(uvLocation, 2, GL_FLOAT, GL_FALSE, 0, m_uvs.constData());
    
    // 绘制全屏四边形
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    
    glDisableVertexAttribArray(posLocation);
    glDisableVertexAttribArray(uvLocation);
    
    m_shaderProgram->release();
}

void GalaxyWidget::updateAnimation()
{
    if (!m_disableAnimation) {
        m_time += 0.016f; // 假设60FPS
    }
    
    // 平滑插值鼠标位置
    const float lerpFactor = 0.05f;
    m_smoothMousePos.setX(m_smoothMousePos.x() + (m_targetMousePos.x() - m_smoothMousePos.x()) * lerpFactor);
    m_smoothMousePos.setY(m_smoothMousePos.y() + (m_targetMousePos.y() - m_smoothMousePos.y()) * lerpFactor);
    
    // 平滑插值鼠标活跃度
    m_smoothMouseActive += (m_targetMouseActive - m_smoothMouseActive) * lerpFactor;
    
    update();
}

void GalaxyWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_mouseInteractionEnabled) {
        updateMousePosition(event->pos());
        m_targetMouseActive = 1.0f;
        m_mouseInside = true;
    }
    QOpenGLWidget::mouseMoveEvent(event);
}

void GalaxyWidget::enterEvent(QEvent *event)
{
    m_mouseInside = true;
    QOpenGLWidget::enterEvent(event);
}

void GalaxyWidget::leaveEvent(QEvent *event)
{
    m_targetMouseActive = 0.0f;
    m_mouseInside = false;
    QOpenGLWidget::leaveEvent(event);
}

void GalaxyWidget::updateMousePosition(const QPoint &pos)
{
    float x = float(pos.x()) / float(width());
    float y = 1.0f - float(pos.y()) / float(height()); // OpenGL坐标系Y轴向上
    m_targetMousePos = QVector2D(x, y);
}

// 参数设置方法实现
void GalaxyWidget::setFocal(const QVector2D &focal)
{
    m_focal = focal;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setFocal(m_focal);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::setRotation(const QVector2D &rotation)
{
    m_rotation = rotation;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setRotation(m_rotation);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::setStarSpeed(float speed)
{
    m_starSpeed = speed;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setStarSpeed(m_starSpeed);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::setDensity(float density)
{
    m_density = density;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setDensity(m_density);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::setHueShift(float hueShift)
{
    m_hueShift = hueShift;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setHueShift(m_hueShift);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::setDisableAnimation(bool disable)
{
    m_disableAnimation = disable;
}

void GalaxyWidget::setSpeed(float speed)
{
    m_speed = speed;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setSpeed(m_speed);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::setMouseInteraction(bool enabled)
{
    m_mouseInteractionEnabled = enabled;
}

void GalaxyWidget::setGlowIntensity(float intensity)
{
    m_glowIntensity = intensity;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setGlowIntensity(m_glowIntensity);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::setSaturation(float saturation)
{
    m_saturation = saturation;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setSaturation(m_saturation);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::setMouseRepulsion(bool enabled)
{
    m_mouseRepulsion = enabled;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setMouseRepulsion(m_mouseRepulsion);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::setRepulsionStrength(float strength)
{
    m_repulsionStrength = strength;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setRepulsionStrength(m_repulsionStrength);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::setTwinkleIntensity(float intensity)
{
    m_twinkleIntensity = intensity;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setTwinkleIntensity(m_twinkleIntensity);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::setRotationSpeed(float speed)
{
    m_rotationSpeed = speed;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setRotationSpeed(m_rotationSpeed);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::setAutoCenterRepulsion(float strength)
{
    m_autoCenterRepulsion = strength;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setAutoCenterRepulsion(m_autoCenterRepulsion);
        m_shaderProgram->release();
    }
}

void GalaxyWidget::setTransparent(bool transparent)
{
    m_transparent = transparent;
    if (m_shaderProgram) {
        m_shaderProgram->bind();
        m_shaderProgram->setTransparent(m_transparent);
        m_shaderProgram->release();
    }
    
    // 更新OpenGL状态
    makeCurrent();
    if (m_transparent) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    } else {
        glDisable(GL_BLEND);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    }
    doneCurrent();
}