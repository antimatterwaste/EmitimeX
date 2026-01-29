#include "prismaticburstwidget.h"
#include <QMatrix4x4>
#include <QMouseEvent>
#include <QOpenGLShaderProgram>
#include <QVector2D>
#include <QVector3D>
#include <QVector4D>
#include <algorithm>
#include <cmath>

// 顶点着色器
static const char *vertexShaderSource =
    "#version 330 core\n"
    "layout (location = 0) in vec2 position;\n"
    "layout (location = 1) in vec2 uv;\n"
    "out vec2 vUv;\n"
    "void main()\n"
    "{\n"
    "    vUv = uv;\n"
    "    gl_Position = vec4(position, 0.0, 1.0);\n"
    "}\n";

// 片段着色器 - 根据JavaScript代码转换
static const char *fragmentShaderSource =
    "#version 330 core\n"
    "out vec4 fragColor;\n"
    "\n"
    "uniform vec2  uResolution;\n"
    "uniform float uTime;\n"
    "\n"
    "uniform float uIntensity;\n"
    "uniform float uSpeed;\n"
    "uniform int   uAnimType;\n"
    "uniform vec2  uMouse;\n"
    "uniform int   uColorCount;\n"
    "uniform float uDistort;\n"
    "uniform vec2  uOffset;\n"
    "uniform sampler2D uGradient;\n"
    "uniform float uNoiseAmount;\n"
    "uniform int   uRayCount;\n"
    "\n"
    "float hash21(vec2 p){\n"
    "    p = floor(p);\n"
    "    float f = 52.9829189 * fract(dot(p, vec2(0.065, 0.005)));\n"
    "    return fract(f);\n"
    "}\n"
    "\n"
    "mat2 rot30(){ return mat2(0.8, -0.5, 0.5, 0.8); }\n"
    "\n"
    "float layeredNoise(vec2 fragPx){\n"
    "    vec2 p = mod(fragPx + vec2(uTime * 30.0, -uTime * 21.0), 1024.0);\n"
    "    vec2 q = rot30() * p;\n"
    "    float n = 0.0;\n"
    "    n += 0.40 * hash21(q);\n"
    "    n += 0.25 * hash21(q * 2.0 + 17.0);\n"
    "    n += 0.20 * hash21(q * 4.0 + 47.0);\n"
    "    n += 0.10 * hash21(q * 8.0 + 113.0);\n"
    "    n += 0.05 * hash21(q * 16.0 + 191.0);\n"
    "    return n;\n"
    "}\n"
    "\n"
    "vec3 rayDir(vec2 frag, vec2 res, vec2 offset, float dist){\n"
    "    float focal = res.y * max(dist, 1e-3);\n"
    "    return normalize(vec3(2.0 * (frag - offset) - res, focal));\n"
    "}\n"
    "\n"
    "float edgeFade(vec2 frag, vec2 res, vec2 offset){\n"
    "    vec2 toC = frag - 0.5 * res - offset;\n"
    "    float r = length(toC) / (0.5 * min(res.x, res.y));\n"
    "    float x = clamp(r, 0.0, 1.0);\n"
    "    float q = x * x * x * (x * (x * 6.0 - 15.0) + 10.0);\n"
    "    float s = q * 0.5;\n"
    "    s = pow(s, 1.5);\n"
    "    float tail = 1.0 - pow(1.0 - s, 2.0);\n"
    "    s = mix(s, tail, 0.2);\n"
    "    float dn = (layeredNoise(frag * 0.15) - 0.5) * 0.0015 * s;\n"
    "    return clamp(s + dn, 0.0, 1.0);\n"
    "}\n"
    "\n"
    "mat3 rotX(float a){ float c = cos(a), s = sin(a); return "
    "mat3(1.0,0.0,0.0, 0.0,c,-s, 0.0,s,c); }\n"
    "mat3 rotY(float a){ float c = cos(a), s = sin(a); return mat3(c,0.0,s, "
    "0.0,1.0,0.0, -s,0.0,c); }\n"
    "mat3 rotZ(float a){ float c = cos(a), s = sin(a); return mat3(c,-s,0.0, "
    "s,c,0.0, 0.0,0.0,1.0); }\n"
    "\n"
    "vec3 sampleGradient(float t){\n"
    "    t = clamp(t, 0.0, 1.0);\n"
    "    return texture(uGradient, vec2(t, 0.5)).rgb;\n"
    "}\n"
    "\n"
    "vec2 rot2(vec2 v, float a){\n"
    "    float s = sin(a), c = cos(a);\n"
    "    return mat2(c, -s, s, c) * v;\n"
    "}\n"
    "\n"
    "float bendAngle(vec3 q, float t){\n"
    "    float a = 0.8 * sin(q.x * 0.55 + t * 0.6)\n"
    "            + 0.7 * sin(q.y * 0.50 - t * 0.5)\n"
    "            + 0.6 * sin(q.z * 0.60 + t * 0.7);\n"
    "    return a;\n"
    "}\n"
    "\n"
    "void main(){\n"
    "    vec2 frag = gl_FragCoord.xy;\n"
    "    float t = uTime * uSpeed;\n"
    "    float jitterAmp = 0.1 * clamp(uNoiseAmount, 0.0, 1.0);\n"
    "    vec3 dir = rayDir(frag, uResolution, uOffset, 1.0);\n"
    "    float marchT = 0.0;\n"
    "    vec3 col = vec3(0.0);\n"
    "    float n = layeredNoise(frag);\n"
    "    vec4 c = cos(t * 0.2 + vec4(0.0, 33.0, 11.0, 0.0));\n"
    "    mat2 M2 = mat2(c.x, c.y, c.z, c.w);\n"
    "    float amp = clamp(uDistort, 0.0, 50.0) * 0.15;\n"
    "\n"
    "    mat3 rot3dMat = mat3(1.0);\n"
    "    if(uAnimType == 1){\n"
    "      vec3 ang = vec3(t * 0.31, t * 0.21, t * 0.17);\n"
    "      rot3dMat = rotZ(ang.z) * rotY(ang.y) * rotX(ang.x);\n"
    "    }\n"
    "    mat3 hoverMat = mat3(1.0);\n"
    "    if(uAnimType == 2){\n"
    "      vec2 m = uMouse * 2.0 - 1.0;\n"
    "      vec3 ang = vec3(m.y * 0.6, m.x * 0.6, 0.0);\n"
    "      hoverMat = rotY(ang.y) * rotX(ang.x);\n"
    "    }\n"
    "\n"
    "    for (int i = 0; i < 44; ++i) {\n"
    "        vec3 P = marchT * dir;\n"
    "        P.z -= 2.0;\n"
    "        float rad = length(P);\n"
    "        vec3 Pl = P * (10.0 / max(rad, 1e-6));\n"
    "\n"
    "        if(uAnimType == 0){\n"
    "            Pl.xz *= M2;\n"
    "        } else if(uAnimType == 1){\n"
    "      Pl = rot3dMat * Pl;\n"
    "        } else {\n"
    "      Pl = hoverMat * Pl;\n"
    "        }\n"
    "\n"
    "        float stepLen = min(rad - 0.3, n * jitterAmp) + 0.1;\n"
    "\n"
    "        float grow = smoothstep(0.35, 3.0, marchT);\n"
    "        float a1 = amp * grow * bendAngle(Pl * 0.6, t);\n"
    "        float a2 = 0.5 * amp * grow * bendAngle(Pl.zyx * 0.5 + 3.1, t * "
    "0.9);\n"
    "        vec3 Pb = Pl;\n"
    "        Pb.xz = rot2(Pb.xz, a1);\n"
    "        Pb.xy = rot2(Pb.xy, a2);\n"
    "\n"
    "        float rayPattern = smoothstep(\n"
    "            0.5, 0.7,\n"
    "            sin(Pb.x + cos(Pb.y) * cos(Pb.z)) *\n"
    "            sin(Pb.z + sin(Pb.y) * cos(Pb.x + t))\n"
    "        );\n"
    "\n"
    "        if (uRayCount > 0) {\n"
    "            float ang = atan(Pb.y, Pb.x);\n"
    "            float comb = 0.5 + 0.5 * cos(float(uRayCount) * ang);\n"
    "            comb = pow(comb, 3.0);\n"
    "            rayPattern *= smoothstep(0.15, 0.95, comb);\n"
    "        }\n"
    "\n"
    "        vec3 spectralDefault = 1.0 + vec3(\n"
    "            cos(marchT * 3.0 + 0.0),\n"
    "            cos(marchT * 3.0 + 1.0),\n"
    "            cos(marchT * 3.0 + 2.0)\n"
    "        );\n"
    "\n"
    "        float saw = fract(marchT * 0.25);\n"
    "        float tRay = saw * saw * (3.0 - 2.0 * saw);\n"
    "        vec3 userGradient = 2.0 * sampleGradient(tRay);\n"
    "        vec3 spectral = (uColorCount > 0) ? userGradient : "
    "spectralDefault;\n"
    "        vec3 base = (0.05 / (0.4 + stepLen))\n"
    "                  * smoothstep(5.0, 0.0, rad)\n"
    "                  * spectral;\n"
    "\n"
    "        col += base * rayPattern;\n"
    "        marchT += stepLen;\n"
    "    }\n"
    "\n"
    "    col *= edgeFade(frag, uResolution, uOffset);\n"
    "    col *= uIntensity;\n"
    "\n"
    "    fragColor = vec4(clamp(col, 0.0, 1.0), 1.0);\n"
    "}\n";

PrismaticBurstWidget::PrismaticBurstWidget(QWidget *parent)
    : QOpenGLWidget(parent),
      m_program(nullptr),
      m_gradientTexture(nullptr),
      m_timer(new QTimer(this)),
      m_startTime(0),
      m_intensity(2.0f),
      m_speed(0.5f),
      m_animationType(1)  // 默认旋转3D
      ,
      m_distort(0.0f),
      m_paused(false),
      m_offsetX(0.0f),
      m_offsetY(0.0f),
      m_hoverDampness(0.0f),
      m_rayCount(0),
      m_mousePos(0.5f, 0.5f),
      m_targetMousePos(0.5f, 0.5f),
      m_textureData(nullptr),
      m_textureSize(0) {
  setAttribute(Qt::WA_TranslucentBackground);

  connect(m_timer, &QTimer::timeout, this,
          static_cast<void (QWidget::*)()>(&QWidget::update));
  //    m_timer->start(16); // 大约60 FPS

  // 初始化纹理数据
  m_textureSize = 64 * 4;  // 最多支持64种颜色，每种颜色4个分量
  m_textureData = new unsigned char[m_textureSize];
  memset(m_textureData, 0, m_textureSize);

  // 设置默认白色
  m_textureData[0] = 255;
  m_textureData[1] = 255;
  m_textureData[2] = 255;
  m_textureData[3] = 255;
}

PrismaticBurstWidget::~PrismaticBurstWidget() {
  // 清理资源
  delete[] m_textureData;

  // 在OpenGL上下文有效时清理资源
  if (context()) {
    makeCurrent();
    // 不再调用cleanupGL()，因为该方法不存在
    doneCurrent();
  }
}

bool PrismaticBurstWidget::initializeShaders() {
  // 创建并编译着色器程序
  m_program = new QOpenGLShaderProgram(this);

  if (!m_program->addShaderFromSourceCode(QOpenGLShader::Vertex,
                                          vertexShaderSource)) {
    return false;
  }

  if (!m_program->addShaderFromSourceCode(QOpenGLShader::Fragment,
                                          fragmentShaderSource)) {
    return false;
  }

  if (!m_program->link()) {
    return false;
  }

  // 获取统一变量的位置
  m_resolutionLoc = m_program->uniformLocation("uResolution");
  m_timeLoc = m_program->uniformLocation("uTime");
  m_intensityLoc = m_program->uniformLocation("uIntensity");
  m_speedLoc = m_program->uniformLocation("uSpeed");
  m_animTypeLoc = m_program->uniformLocation("uAnimType");
  m_mouseLoc = m_program->uniformLocation("uMouse");
  m_colorCountLoc = m_program->uniformLocation("uColorCount");
  m_distortLoc = m_program->uniformLocation("uDistort");
  m_offsetLoc = m_program->uniformLocation("uOffset");
  m_gradientLoc = m_program->uniformLocation("uGradient");
  m_noiseAmountLoc = m_program->uniformLocation("uNoiseAmount");
  m_rayCountLoc = m_program->uniformLocation("uRayCount");

  return true;
}

void PrismaticBurstWidget::initializeGL() {
  initializeOpenGLFunctions();

  if (!initializeShaders()) {
    return;
  }

  // 设置背景为透明
  glClearColor(0.0f, 0.0f, 0.0f, 0.0f);

  // 设置视口
  glViewport(0, 0, width(), height());

  // 启用深度测试
  glEnable(GL_DEPTH_TEST);

  // 启用混合
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  // 创建VAO
  m_vao.create();
  m_vao.bind();

  // 创建VBO
  m_vbo.create();
  m_vbo.bind();

  // 定义三角形带顶点（全屏四边形）
  float vertices[] = {
      -1.0f, -1.0f, 0.0f, 0.0f,  // 左下角
      1.0f,  -1.0f, 1.0f, 0.0f,  // 右下角
      -1.0f, 1.0f,  0.0f, 1.0f,  // 左上角
      1.0f,  1.0f,  1.0f, 1.0f   // 右上角
  };

  m_vbo.allocate(vertices, sizeof(vertices));

  // 设置顶点属性指针
  m_program->enableAttributeArray(0);  // position
  m_program->setAttributeBuffer(0, GL_FLOAT, 0, 2, 4 * sizeof(float));

  m_program->enableAttributeArray(1);  // uv
  m_program->setAttributeBuffer(1, GL_FLOAT, 2 * sizeof(float), 2,
                                4 * sizeof(float));

  // 创建渐变纹理
  m_gradientTexture = new QOpenGLTexture(QOpenGLTexture::Target2D);
  m_gradientTexture->setSize(1, 1);
  m_gradientTexture->setFormat(QOpenGLTexture::RGBA8_UNorm);
  m_gradientTexture->allocateStorage();

  // 设置纹理参数
  m_gradientTexture->setWrapMode(QOpenGLTexture::ClampToEdge);
  m_gradientTexture->setMinificationFilter(QOpenGLTexture::Linear);
  m_gradientTexture->setMagnificationFilter(QOpenGLTexture::Linear);

  m_startTime = QDateTime::currentMSecsSinceEpoch();
}

void PrismaticBurstWidget::resizeGL(int w, int h) { glViewport(0, 0, w, h); }

void PrismaticBurstWidget::paintGL() {
  // 计算经过的时间
  qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
  float elapsedSeconds = (currentTime - m_startTime) / 1000.0f;

  // 清除缓冲区
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  // 使用着色器程序
  m_program->bind();

  // 设置统一变量
  m_program->setUniformValue(m_resolutionLoc, QVector2D(width(), height()));
  m_program->setUniformValue(m_timeLoc,
                             m_paused ? 0.0f : elapsedSeconds * m_speed);
  m_program->setUniformValue(m_intensityLoc, m_intensity);
  m_program->setUniformValue(m_speedLoc, m_speed);
  m_program->setUniformValue(m_animTypeLoc, m_animationType);
  m_program->setUniformValue(m_mouseLoc, m_mousePos);
  m_program->setUniformValue(m_distortLoc, m_distort);
  m_program->setUniformValue(m_offsetLoc, QVector2D(m_offsetX, m_offsetY));
  m_program->setUniformValue(m_noiseAmountLoc, 0.8f);
  m_program->setUniformValue(m_rayCountLoc, m_rayCount);

  // 更新纹理数据
  if (!m_colors.isEmpty()) {
    int colorCount = std::min(m_colors.size(), 64);
    m_program->setUniformValue(m_colorCountLoc, colorCount);

    // 更新纹理数据
    for (int i = 0; i < colorCount; i++) {
      QColor color = m_colors[i];
      m_textureData[i * 4 + 0] = static_cast<unsigned char>(color.red());
      m_textureData[i * 4 + 1] = static_cast<unsigned char>(color.green());
      m_textureData[i * 4 + 2] = static_cast<unsigned char>(color.blue());
      m_textureData[i * 4 + 3] = static_cast<unsigned char>(color.alpha());
    }

    m_gradientTexture->setData(QOpenGLTexture::RGBA, QOpenGLTexture::UInt8,
                               m_textureData);
  } else {
    m_program->setUniformValue(m_colorCountLoc, 0);
  }

  // 绑定纹理到统一变量
  m_gradientTexture->bind(0);
  m_program->setUniformValue(m_gradientLoc, 0);

  // 绘制四边形
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

  m_program->release();
}

void PrismaticBurstWidget::mouseMoveEvent(QMouseEvent *event) {
  updateMousePosition(event->pos());
  QOpenGLWidget::mouseMoveEvent(event);
}

void PrismaticBurstWidget::showEvent(QShowEvent *event) {
  Q_UNUSED(event)
  if (m_timer && !m_timer->isActive()) {
    qDebug() << "start_timer";
    m_timer->start(16);
  }
}

void PrismaticBurstWidget::hideEvent(QHideEvent *event) {
  Q_UNUSED(event)
  if (m_timer && m_timer->isActive()) {
    qDebug() << "stop_timer";
    m_timer->stop();
  }
}

void PrismaticBurstWidget::updateMousePosition(const QPoint &pos) {
  float x = static_cast<float>(pos.x()) / static_cast<float>(width());
  float y = 1.0f - static_cast<float>(pos.y()) /
                       static_cast<float>(height());  // 翻转Y轴

  m_targetMousePos = QVector2D(x, y);

  // 如果启用了悬停模式，平滑地更新鼠标位置
  if (m_animationType == 2 && m_hoverDampness > 0) {
    float tau = 0.02f + std::max(0.0f, std::min(1.0f, m_hoverDampness)) * 0.5f;
    float alpha = 1.0f - exp(-1.0f / (60.0f * tau));  // 基于帧率调整

    m_mousePos.setX(m_mousePos.x() +
                    (m_targetMousePos.x() - m_mousePos.x()) * alpha);
    m_mousePos.setY(m_mousePos.y() +
                    (m_targetMousePos.y() - m_mousePos.y()) * alpha);
  } else {
    m_mousePos = m_targetMousePos;
  }
}

// 设置方法实现
void PrismaticBurstWidget::setIntensity(float intensity) {
  m_intensity = intensity;
  update();
}

void PrismaticBurstWidget::setSpeed(float speed) {
  m_speed = speed;
  update();
}

void PrismaticBurstWidget::setAnimationType(int type) {
  m_animationType = type;
  update();
}

void PrismaticBurstWidget::setColors(const QList<QColor> &colors) {
  m_colors = colors;
  update();
}

void PrismaticBurstWidget::setDistort(float distort) {
  m_distort = distort;
  update();
}

void PrismaticBurstWidget::setPaused(bool paused) {
  m_paused = paused;
  update();
}

void PrismaticBurstWidget::setOffset(float x, float y) {
  m_offsetX = x;
  m_offsetY = y;
  update();
}

void PrismaticBurstWidget::setHoverDampness(float dampness) {
  m_hoverDampness = dampness;
  update();
}

void PrismaticBurstWidget::setRayCount(int count) {
  m_rayCount = count;
  update();
}
