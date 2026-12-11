"""QPainter implementation of the startup painter interface (model space = the 466 px Torus face)."""
from PySide6.QtCore import Qt, QPointF, QRectF, QLineF
from PySide6.QtGui import QColor, QPen, QPolygonF, QPainterPath, QLinearGradient
from studio_theme import gray_mask

class QtStartupPainter:
    def __init__(self, p):
        self.p = p
    @staticmethod
    def color(rgb, alpha):
        return QColor(rgb[0], rgb[1], rgb[2], max(0, min(255, round(alpha * 255))))
    def _pen(self, radius, rgb, alpha):
        pen = QPen(self.color(rgb, alpha), max(.3, 2 * radius)); pen.setCapStyle(Qt.RoundCap); pen.setJoinStyle(Qt.RoundJoin)
        return pen
    def line(self, x0, y0, x1, y1, radius, rgb, alpha):
        if alpha <= .002: return
        self.p.setPen(self._pen(radius, rgb, alpha)); self.p.drawLine(QLineF(x0, y0, x1, y1))
    def dot(self, x, y, radius, rgb, alpha):
        if alpha <= .002: return
        self.p.setPen(Qt.NoPen); self.p.setBrush(self.color(rgb, alpha)); r = radius + .5
        self.p.drawEllipse(QPointF(x, y), r, r)
    def stroke(self, points, radius, rgb, alpha):
        if alpha <= .002 or len(points) < 2: return
        path = QPainterPath(QPointF(*points[0]))
        for x, y in points[1:]: path.lineTo(x, y)
        self.p.setPen(self._pen(radius, rgb, alpha)); self.p.setBrush(Qt.NoBrush); self.p.drawPath(path)
    def polygon(self, points, rgb, alpha):
        if alpha <= .002 or len(points) < 3: return
        self.p.setPen(Qt.NoPen); self.p.setBrush(self.color(rgb, alpha))
        self.p.drawPolygon(QPolygonF([QPointF(x, y) for x, y in points]))
    def logo(self, x, y, alpha, clip=None):
        if alpha <= .002: return
        img = gray_mask('assets/preview/halo_logo.png')
        self.p.save(); self.p.setOpacity(alpha)
        if clip: self.p.setClipRect(QRectF(clip[0], y - 2, clip[1] - clip[0], img.height() + 4))
        self.p.drawImage(QRectF(x, y, img.width(), img.height()), img); self.p.restore()
    def wedge(self, x0, y0, x1, y1, w0, w1, rgb, a0, a1):
        """A straight stroke whose half width and opacity change linearly from (x0,y0) to (x1,y1)."""
        if max(a0, a1) <= .002: return
        dx, dy = x1 - x0, y1 - y0; l = (dx * dx + dy * dy) ** .5
        if l < 1e-3: return
        nx, ny = -dy / l, dx / l
        gr = QLinearGradient(x0, y0, x1, y1); gr.setColorAt(0, self.color(rgb, a0)); gr.setColorAt(1, self.color(rgb, a1))
        pts = [(x0 + nx * w0, y0 + ny * w0), (x1 + nx * w1, y1 + ny * w1), (x1 - nx * w1, y1 - ny * w1), (x0 - nx * w0, y0 - ny * w0)]
        self.p.setPen(Qt.NoPen); self.p.setBrush(gr); self.p.drawPolygon(QPolygonF([QPointF(x, y) for x, y in pts]))
    def mask(self, rel, x, y, width, alpha):
        """A white coverage image (black background) scaled to the given width."""
        if alpha <= .002: return
        img = gray_mask(rel); h = width * img.height() / img.width()
        self.p.save(); self.p.setOpacity(alpha); self.p.drawImage(QRectF(x, y, width, h), img); self.p.restore()
