#include "tools.h"
#include <QApplication>
#include <QDesktopWidget>
#include <QPainter>
#include <climits>
#include <cmath>
#include <random>
#include <thread>
#include "window_blur_defins.h"
#include "windows.h"

namespace Tools {
static thread_local std::mt19937_64 rng_engine([]() {
  // 使用随机设备和时间戳混合播种，增强随机性
  std::random_device rd;
  auto seed = rd() ^
              static_cast<uint64_t>(
                  std::chrono::steady_clock::now().time_since_epoch().count()) ^
              (static_cast<uint64_t>(
                   std::hash<std::thread::id>()(std::this_thread::get_id()))
               << 1);
  return std::mt19937_64(seed);
}());

QPainterPath get_rounded_rect_path(const QRectF &rect, int radius) {
  QPainterPath path;
  if (radius <= 0) {
    path.addRect(rect);
    return path;
  }

  // 修正半径（避免超过矩形一半大小）
  const qreal maxRadius = qMin(rect.width(), rect.height()) / 2;
  radius = std::min<int>(radius, maxRadius);

  // 矩形边界坐标
  const qreal x = rect.x();
  const qreal y = rect.y();
  const qreal w = rect.width();
  const qreal h = rect.height();
  const qreal right = x + w;
  const qreal bottom = y + h;

  // 贝塞尔曲线控制点系数（关键参数，影响曲率连续性）
  // 经过数学优化，此值可使曲线与直线衔接处曲率连续
  //  const qreal c = radius * 0.5522847498;
  const qreal c = radius * 0.6522847498;

  // 开始绘制路径（从左上角右侧的直线起点开始）
  path.moveTo(x + radius, y);

  // 右上角曲线（从顶部直线过渡到右侧直线）
  path.lineTo(right - radius, y);  // 顶部直线
  path.cubicTo(                    // 三次贝塞尔曲线
      right - radius + c, y,       // 控制点1
      right, y + radius - c,       // 控制点2
      right, y + radius            // 终点
  );

  // 右下角曲线（从右侧直线过渡到底部直线）
  path.lineTo(right, bottom - radius);      // 右侧直线
  path.cubicTo(right, bottom - radius + c,  // 控制点1
               right - radius + c, bottom,  // 控制点2
               right - radius, bottom       // 终点
  );

  // 左下角曲线（从底部直线过渡到左侧直线）
  path.lineTo(x + radius, bottom);      // 底部直线
  path.cubicTo(x + radius - c, bottom,  // 控制点1
               x, bottom - radius + c,  // 控制点2
               x, bottom - radius       // 终点
  );

  // 左上角曲线（从左侧直线过渡到顶部直线）
  path.lineTo(x, y + radius);      // 左侧直线
  path.cubicTo(x, y + radius - c,  // 控制点1
               x + radius - c, y,  // 控制点2
               x + radius, y       // 终点（闭合路径）
  );

  path.closeSubpath();  // 闭合路径
  return path;
}

int text_width(const QFont &font, const QString &str) {
  QFontMetrics metrics(font);
  return metrics.width(str);
}

int font_height(const QFont &font) {
  QFontMetrics metrics(font);
  return metrics.height();
}

void mock_click_pt(const QPoint &pt) {
  DWORD x = static_cast<DWORD>(pt.x());
  DWORD y = static_cast<DWORD>(pt.y());
  SetCursorPos(static_cast<int>(x), static_cast<int>(y));
  mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_LEFTDOWN, x, y, 0, 0);
  mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_LEFTUP, x, y, 0, 0);
}

void config_painter(QPainter &painter) {
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  painter.setBrush(Qt::NoBrush);
}

QPixmap rounded_shaded_rect_pix(int corner_width, int shade_width,
                                const QBrush &brush, const QColor &shade_color,
                                const QSize &size) {
  if (size.isNull() || !size.isValid()) {
    return QPixmap();
  }
  auto calc_alpha = [shade_width](int step) {
    double base = std::abs(step - shade_width);
    return static_cast<int>(std::pow(base, 2.5));
  };
  QRect non_shade_rect =
      QRect(shade_width, shade_width, size.width() - shade_width * 2,
            size.height() - shade_width * 2);
  QPixmap pix(size);
  pix.fill(Qt::transparent);
  QPainter painter(&pix);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  for (int i = 0; i <= shade_width; ++i) {
    int alpha = calc_alpha(i);
    if (alpha < 0) {
      alpha = 0;
    }
    if (alpha > 255) {
      alpha = 255;
    }
    QColor color(shade_color);
    color.setAlpha(alpha);
    QPen pen;
    pen.setWidthF(1.5);
    pen.setColor(color);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(Tools::get_rounded_rect_path(
        non_shade_rect.adjusted(-i, -i, i, i), corner_width + i));
  }
  painter.setPen(Qt::NoPen);
  painter.setBrush(brush);
  painter.drawPath(Tools::get_rounded_rect_path(non_shade_rect, corner_width));
  return pix;
}

QPixmap pure_color_pix(const QSize &size, const QColor &color) {
  if (size.isNull() || !size.isValid()) {
    return QPixmap();
  }
  QPixmap pix(size);
  pix.fill(Qt::transparent);
  QPainter painter(&pix);
  painter.fillRect(pix.rect(), color);
  return pix;
}

void raise_window(WId window_id) {
  ::SetWindowPos(HWND(window_id), HWND_TOPMOST, 0 /*x*/, 0 /*y*/, 0 /*cx*/,
                 0 /*cy*/, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
}

void move_cursor(const QPoint &global_pos) { QCursor::setPos(global_pos); }

void set_window_blured(WId win_id, bool is_blur) {
  HWND handle = (HWND)win_id;
  HMODULE hUser = GetModuleHandle(L"user32.dll");
  if (hUser) {
    WindowBlur::window_blur setWindowCompositionAttribute =
        (WindowBlur::window_blur)GetProcAddress(
            hUser, "SetWindowCompositionAttribute");
    if (setWindowCompositionAttribute) {
      WindowBlur::AccentPolicy accent = {

          !is_blur ? WindowBlur::ACCENT_DISABLED
                   : WindowBlur::ACCENT_ENABLE_BLURBEHIND,
          0, 0, 0};
      WindowBlur::WindowCompositionAttributeData data;
      data.Attribute = WindowBlur::WCA_ACCENT_POLICY;
      data.Data = reinterpret_cast<int *>(&accent);
      data.SizeOfData = sizeof(accent);
      setWindowCompositionAttribute(handle, &data);
    }
  }
}

QString double_format_str(double value) {
  return QString::number(value, 'f', 8).replace(QRegExp("\\.?0+$"), "");
}

QStringList split_str_by_width(const QString &str, const QFontMetrics &metrics,
                               int width, const QString &single_line_prefix) {
  QStringList list;
  QString element = single_line_prefix;
  int i = 0;
  for (; i < str.size(); ++i) {
    if ((metrics.width(element) + metrics.width(str.at(i))) <= width) {
      element += str.at(i);
    } else {
      list << element;
      element = single_line_prefix + str.at(i);
    }
  }
  list << element;
  return list;
}

}  // namespace Tools

int Tools::random_int(int min, int max) {
  std::uniform_int_distribution<int> dist(min, max);
  return dist(rng_engine);
}

QSize Tools::desktop_size() {
  if (!qApp || !qApp->desktop()) {
    return QSize();
  }
  return qApp->desktop()->size();
}

QPixmap Tools::get_noise_pix(const QSize &size, int noise_width, int rgba_max) {
  // 将QPixmap转换为可直接操作的QImage，使用RGB32格式便于像素操作
  QImage image{size, QImage::Format_ARGB32};

  // 锁定图像数据，获取像素指针
  uchar *bits = image.bits();
  int width = image.width();
  int height = image.height();
  int bytesPerLine = image.bytesPerLine();

  int y = 0;
  while (y < height) {
    int x = 0;
    while (x < width) {
      int max = rgba_max;
      int r = random_int(0, max);
      int g = random_int(0, max);
      int b = random_int(0, max);
      int a = random_int(0, max);
      for (int i = 0; i < noise_width; ++i) {
        if (y + i >= height) {
          break;
        }
        uint *line = reinterpret_cast<uint *>(bits + (y + i) * bytesPerLine);
        for (int j = 0; j < noise_width; ++j) {
          if (x + j >= width) {
            break;
          }
          line[x + j] = qRgba(r, g, b, a);
        }
      }
      x += noise_width;
    }
    y += noise_width;
  }
  return QPixmap::fromImage(image);
}
