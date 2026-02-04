#ifndef SHADERPROGRAM_H
#define SHADERPROGRAM_H

#include <QOpenGLShaderProgram>
#include <QOpenGLFunctions>
#include <QVector2D>
#include <QVector3D>

class ShaderProgram : public QOpenGLShaderProgram
{
public:
    explicit ShaderProgram(QObject *parent = nullptr);
    
    bool loadShaders();
    
    // Uniform setters
    void setTime(float time);
    void setResolution(const QVector3D &resolution);
    void setFocal(const QVector2D &focal);
    void setRotation(const QVector2D &rotation);
    void setStarSpeed(float speed);
    void setDensity(float density);
    void setHueShift(float hueShift);
    void setSpeed(float speed);
    void setMouse(const QVector2D &mouse);
    void setGlowIntensity(float intensity);
    void setSaturation(float saturation);
    void setMouseRepulsion(bool enabled);
    void setTwinkleIntensity(float intensity);
    void setRotationSpeed(float speed);
    void setRepulsionStrength(float strength);
    void setMouseActiveFactor(float factor);
    void setAutoCenterRepulsion(float strength);
    void setTransparent(bool transparent);

private:
    bool compileShaderFromFile(QOpenGLShader::ShaderType type, const QString &filePath);
};

#endif // SHADERPROGRAM_H