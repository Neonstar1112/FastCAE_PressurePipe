#include "ScanCurveWidget.h"
#include <QPainter>
#include <QPaintEvent>
#include <QPolygonF>
#include <cmath>

ScanCurveWidget::ScanCurveWidget(QWidget* parent)
	: QWidget(parent)
{
	setMinimumSize(360, 260);
}

void ScanCurveWidget::setData(const QVector<double>& xs,
							  const QVector<double>& y1,
							  const QVector<double>& y2,
							  const QString& xLabel,
							  const QString& yLabel,
							  const QString& s1,
							  const QString& s2)
{
	_xs = xs;
	_y1 = y1;
	_y2 = y2;
	_xLabel = xLabel;
	_yLabel = yLabel;
	_s1 = s1;
	_s2 = s2;
	update();
}

void ScanCurveWidget::paintEvent(QPaintEvent*)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing, true);
	p.fillRect(rect(), Qt::white);

	if (_xs.size() < 2)
	{
		p.setPen(Qt::gray);
		p.drawText(rect(), Qt::AlignCenter, tr("暂无数据，请先执行参数扫描"));
		return;
	}

	const int ml = 70, mr = 30, mt = 30, mb = 48;
	const int w = width(), h = height();
	const QRect plot(ml, mt, w - ml - mr, h - mt - mb);
	if (plot.width() <= 10 || plot.height() <= 10)
		return;

	double xmin = _xs.first(), xmax = _xs.first();
	for (double v : _xs) { xmin = qMin(xmin, v); xmax = qMax(xmax, v); }
	double ymin = _y1.first(), ymax = _y1.first();
	for (double v : _y1) { ymin = qMin(ymin, v); ymax = qMax(ymax, v); }
	for (double v : _y2) { ymin = qMin(ymin, v); ymax = qMax(ymax, v); }

	double xpad = (xmax - xmin) * 0.05;
	double ypad = (ymax - ymin) * 0.10;
	if (xpad == 0.0) xpad = 1.0;
	if (ypad == 0.0) ypad = 1.0;
	xmin -= xpad; xmax += xpad;
	ymin -= ypad; ymax += ypad;

	auto mapX = [&](double x) {
		return plot.left() + (x - xmin) / (xmax - xmin) * plot.width();
	};
	auto mapY = [&](double y) {
		return plot.bottom() - (y - ymin) / (ymax - ymin) * plot.height();
	};

	// 网格与刻度
	p.setPen(QPen(QColor(230, 230, 230), 1));
	QFont f = p.font();
	f.setPointSize(8);
	p.setFont(f);

	const int nx = 5, ny = 5;
	for (int i = 0; i <= nx; ++i)
	{
		double x = xmin + (xmax - xmin) * i / nx;
		int sx = qRound(mapX(x));
		p.drawLine(sx, plot.top(), sx, plot.bottom());
		p.setPen(Qt::darkGray);
		p.drawText(QRect(sx - 40, plot.bottom() + 4, 80, 16),
				   Qt::AlignHCenter | Qt::AlignTop, QString::number(x, 'g', 4));
		p.setPen(QPen(QColor(230, 230, 230), 1));
	}
	for (int i = 0; i <= ny; ++i)
	{
		double y = ymin + (ymax - ymin) * i / ny;
		int sy = qRound(mapY(y));
		p.drawLine(plot.left(), sy, plot.right(), sy);
		p.setPen(Qt::darkGray);
		p.drawText(QRect(0, sy - 8, ml - 6, 16),
				   Qt::AlignRight | Qt::AlignVCenter, QString::number(y, 'g', 4));
		p.setPen(QPen(QColor(230, 230, 230), 1));
	}

	// 坐标轴
	p.setPen(QPen(Qt::black, 1.4));
	p.drawLine(plot.left(), plot.top(), plot.left(), plot.bottom());
	p.drawLine(plot.left(), plot.bottom(), plot.right(), plot.bottom());

	// 轴标题
	p.setPen(Qt::black);
	p.drawText(QRect(plot.left(), plot.bottom() + 24, plot.width(), 20),
			   Qt::AlignHCenter | Qt::AlignTop, _xLabel);
	p.save();
	p.translate(14, plot.center().y());
	p.rotate(-90);
	p.drawText(QRect(-60, -20, 120, 20), Qt::AlignCenter, _yLabel);
	p.restore();

	// 折线
	auto drawSeries = [&](const QVector<double>& ys, const QColor& color) {
		if (ys.size() < 2)
			return;
		QPolygonF poly;
		for (int i = 0; i < _xs.size() && i < ys.size(); ++i)
			poly << QPointF(mapX(_xs[i]), mapY(ys[i]));
		p.setPen(QPen(color, 2));
		p.setBrush(Qt::NoBrush);
		p.drawPolyline(poly);
		p.setBrush(color);
		for (const QPointF& pt : poly)
			p.drawEllipse(pt, 3, 3);
	};

	drawSeries(_y1, QColor(30, 110, 210));
	drawSeries(_y2, QColor(220, 60, 60));

	// 图例
	int lx = plot.right() - 170;
	int ly = plot.top() + 6;
	p.setPen(Qt::black);
	p.drawRect(lx, ly, 160, 42);
	p.setBrush(QColor(30, 110, 210));
	p.drawRect(lx + 8, ly + 6, 12, 12);
	p.setBrush(Qt::NoBrush);
	p.drawText(QRect(lx + 26, ly + 4, 130, 16), Qt::AlignLeft | Qt::AlignVCenter, _s1);
	p.setBrush(QColor(220, 60, 60));
	p.drawRect(lx + 8, ly + 24, 12, 12);
	p.setBrush(Qt::NoBrush);
	p.drawText(QRect(lx + 26, ly + 22, 130, 16), Qt::AlignLeft | Qt::AlignVCenter, _s2);
}
