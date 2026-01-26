#ifndef QT_TOOLS_HPP
#define QT_TOOLS_HPP

//////////////////////////////////////////////////////////////////////////////

#include <QPixmap>
#include <QSize>

//////////////////////////////////////////////////////////////////////////////

namespace Tools {
QSize desktop_size();
QPixmap pure_color_pix(const QSize& size, const QColor& color);
QPixmap get_noise_pix(const QSize& size, int noise_width, int rgba_max);
QPixmap rounded_shaded_rect_pix(int corner_width, int shade_width,
                                const QBrush& brush, const QColor& shade_color,
                                const QSize& size);
void move_cursor(const QPoint& global_pos);
int random_int(int min, int max);
QPainterPath get_rounded_rect_path(const QRectF& rect, int radius);
int text_width(const QFont& font, const QString& str);
int font_height(const QFont& font);
void mock_click_pt(const QPoint& pt);
void config_painter(QPainter& painter);
void raise_window(WId window_id);
void set_window_blured(WId win_id, bool is_blur = true);
QString double_format_str(double value);
QStringList split_str_by_width(const QString& str, const QFontMetrics& metrics,
                               int width, const QString& single_line_prefix);
}  // namespace Tools

//////////////////////////////////////////////////////////////////////////////

#endif  // QT_TOOLS_HPP
