#ifndef PRISMATICBURSTWIDGET_H
#define PRISMATICBURSTWIDGET_H

#include <QDateTime>
#include <QList>
#include <QMouseEvent>
#include <QOpenGLBuffer>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLWidget>
#include <QTimer>
#include <QWheelEvent>

class PrismaticBurstWidget : public QOpenGLWidget,
                             protected QOpenGLFunctions_3_3_Core {
  Q_OBJECT

 public:
  explicit PrismaticBurstWidget(QWidget *parent = nullptr);
  ~PrismaticBurstWidget();

  // 设置参数的方法
  void setIntensity(float intensity);
  void setSpeed(float speed);
  void setAnimationType(int type);  // 0: static, 1: rotate3d, 2: hover
  void setColors(const QList<QColor> &colors);
  void setDistort(float distort);
  void setPaused(bool paused);
  void setOffset(float x, float y);
  void setHoverDampness(float dampness);
  void setRayCount(int count);

 protected:
  void initializeGL() override;
  void resizeGL(int w, int h) override;
  void paintGL() override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void showEvent(QShowEvent *event) override;
  void hideEvent(QHideEvent *event) override;

 private:
  bool initializeShaders();
  void updateMousePosition(const QPoint &pos);

  QOpenGLShaderProgram *m_program;
  QOpenGLVertexArrayObject m_vao;
  QOpenGLBuffer m_vbo;
  QOpenGLTexture *m_gradientTexture;

  QTimer *m_timer;
  qint64 m_startTime;

  // 统一变量位置
  int m_resolutionLoc;
  int m_timeLoc;
  int m_intensityLoc;
  int m_speedLoc;
  int m_animTypeLoc;
  int m_mouseLoc;
  int m_colorCountLoc;
  int m_distortLoc;
  int m_offsetLoc;
  int m_gradientLoc;
  int m_noiseAmountLoc;
  int m_rayCountLoc;

  // 参数
  float m_intensity;
  float m_speed;
  int m_animationType;
  QList<QColor> m_colors;
  float m_distort;
  bool m_paused;
  float m_offsetX, m_offsetY;
  float m_hoverDampness;
  int m_rayCount;

  // 鼠标位置
  QVector2D m_mousePos;
  QVector2D m_targetMousePos;

  // 纹理数据
  unsigned char *m_textureData;
  int m_textureSize;
};

#endif  // PRISMATICBURSTWIDGET_H
