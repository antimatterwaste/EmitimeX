#include "shaderprogram.h"
#include <QFile>
#include <QDebug>
#include <QOpenGLShader>

ShaderProgram::ShaderProgram(QObject *parent)
    : QOpenGLShaderProgram(parent)
{
}

bool ShaderProgram::loadShaders()
{
    // 加载顶点着色器
    if (!compileShaderFromFile(QOpenGLShader::Vertex, ":/shaders/vertex.glsl")) {
        qCritical() << "Failed to compile vertex shader";
        return false;
    }

    // 加载片段着色器
    if (!compileShaderFromFile(QOpenGLShader::Fragment, ":/shaders/fragment.glsl")) {
        qCritical() << "Failed to compile fragment shader";
        return false;
    }

    // 链接着色器程序
    if (!link()) {
        qCritical() << "Failed to link shader program:" << log();
        return false;
    }

    return true;
}

bool ShaderProgram::compileShaderFromFile(QOpenGLShader::ShaderType type, const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Cannot open shader file:" << filePath;
        return false;
    }

    QString source = file.readAll();
    file.close();

    QOpenGLShader *shader = new QOpenGLShader(type, this);
    if (!shader->compileSourceCode(source.toLatin1())) {
        qCritical() << "Shader compilation failed:" << shader->log();
        return false;
    }

    addShader(shader);
    return true;
}

void ShaderProgram::setTime(float time)
{
    setUniformValue("uTime", time);
}

void ShaderProgram::setResolution(const QVector3D &resolution)
{
    setUniformValue("uResolution", resolution);
}

void ShaderProgram::setFocal(const QVector2D &focal)
{
    setUniformValue("uFocal", focal);
}

void ShaderProgram::setRotation(const QVector2D &rotation)
{
    setUniformValue("uRotation", rotation);
}

void ShaderProgram::setStarSpeed(float speed)
{
    setUniformValue("uStarSpeed", speed);
}

void ShaderProgram::setDensity(float density)
{
    setUniformValue("uDensity", density);
}

void ShaderProgram::setHueShift(float hueShift)
{
    setUniformValue("uHueShift", hueShift);
}

void ShaderProgram::setSpeed(float speed)
{
    setUniformValue("uSpeed", speed);
}

void ShaderProgram::setMouse(const QVector2D &mouse)
{
    setUniformValue("uMouse", mouse);
}

void ShaderProgram::setGlowIntensity(float intensity)
{
    setUniformValue("uGlowIntensity", intensity);
}

void ShaderProgram::setSaturation(float saturation)
{
    setUniformValue("uSaturation", saturation);
}

void ShaderProgram::setMouseRepulsion(bool enabled)
{
    setUniformValue("uMouseRepulsion", enabled);
}

void ShaderProgram::setTwinkleIntensity(float intensity)
{
    setUniformValue("uTwinkleIntensity", intensity);
}

void ShaderProgram::setRotationSpeed(float speed)
{
    setUniformValue("uRotationSpeed", speed);
}

void ShaderProgram::setRepulsionStrength(float strength)
{
    setUniformValue("uRepulsionStrength", strength);
}

void ShaderProgram::setMouseActiveFactor(float factor)
{
    setUniformValue("uMouseActiveFactor", factor);
}

void ShaderProgram::setAutoCenterRepulsion(float strength)
{
    setUniformValue("uAutoCenterRepulsion", strength);
}

void ShaderProgram::setTransparent(bool transparent)
{
    setUniformValue("uTransparent", transparent);
}