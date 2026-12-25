#ifndef SCANCURVEWIDGET_H
#define SCANCURVEWIDGET_H

#include <QWidget>
#include <QVector>
#include <QString>

class ScanCurveWidget : public QWidget
{
public:
	explicit ScanCurveWidget(QWidget* parent = nullptr);

	void setData(const QVector<double>& xs,
				 const QVector<double>& y1,
				 const QVector<double>& y2,
				 const QString& xLabel,
				 const QString& yLabel,
				 const QString& s1,
				 const QString& s2);

protected:
	void paintEvent(QPaintEvent* event) override;

private:
	QVector<double> _xs;
	QVector<double> _y1;
	QVector<double> _y2;
	QString _xLabel;
	QString _yLabel;
	QString _s1;
	QString _s2;
};

#endif
