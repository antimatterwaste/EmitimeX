#ifndef GALAXYWIDGET_H
#define GALAXYWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QTimer>
#include <QMouseEvent>
#include <QVector2D>
#include <QVector3D>
#include <QVector>
#include "shaderprogram.h"

class GalaxyWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

public:
    explicit GalaxyWidget(QWidget *parent = nullptr);
    ~GalaxyWidget() override;

    // 参数设置方法
    void setFocal(const QVector2D &focal);
    void setRotation(const QVector2D &rotation);
    void setStarSpeed(float speed);
    void setDensity(float density);
    void setHueShift(float hueShift);
    void setDisableAnimation(bool disable);
    void setSpeed(float speed);
    void setMouseInteraction(bool enabled);
    void setGlowIntensity(float intensity);
    void setSaturation(float saturation);
    void setMouseRepulsion(bool enabled);
    void setRepulsionStrength(float strength);
    void setTwinkleIntensity(float intensity);
    void setRotationSpeed(float speed);
    void setAutoCenterRepulsion(float strength);
    void setTransparent(bool transparent);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;

private slots:
    void updateAnimation();

private:
    void setupGeometry();
    void updateMousePosition(const QPoint &pos);

    ShaderProgram *m_shaderProgram;
    QTimer *m_animationTimer;
    
    // 顶点数据
    QVector<GLfloat> m_vertices;
    QVector<GLfloat> m_uvs;
    
    // 动画参数
    float m_time;
    bool m_disableAnimation;
    
    // 鼠标相关
    QVector2D m_targetMousePos;
    QVector2D m_smoothMousePos;
    float m_targetMouseActive;
    float m_smoothMouseActive;
    bool m_mouseInteractionEnabled;
    bool m_mouseInside;
    
    // 星系参数
    QVector2D m_focal;
    QVector2D m_rotation;
    float m_starSpeed;
    float m_density;
    float m_hueShift;
    float m_speed;
    float m_glowIntensity;
    float m_saturation;
    bool m_mouseRepulsion;
    float m_twinkleIntensity;
    float m_rotationSpeed;
    float m_repulsionStrength;
    float m_autoCenterRepulsion;
    bool m_transparent;
};

#endif // GALAXYWIDGET_H