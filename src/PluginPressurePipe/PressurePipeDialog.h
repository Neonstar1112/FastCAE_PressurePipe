#ifndef PRESSUREPIPEDIALOG_H
#define PRESSUREPIPEDIALOG_H

#include <QDialog>
#include <QVector>

class QDoubleSpinBox;
class QSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTextEdit;
class QTabWidget;
class ScanCurveWidget;

namespace GUI { class MainWindow; }

class PressurePipeDialog : public QDialog
{
	Q_OBJECT
public:
	explicit PressurePipeDialog(GUI::MainWindow* m, QWidget* parent = nullptr);
	~PressurePipeDialog();

private slots:
	void onGenerate();
	void onSolve();
	void onVerify();
	void onScan();
	void onReport();
	void onBrowseCCX();
	void queryMeshInfo();

private:
	struct VerifyResult
	{
		bool valid = false;
		double fea_inner = 0, lame_inner = 0, err_inner = 0;
		double fea_outer = 0, lame_outer = 0, err_outer = 0;
		double max_err = 0;
		QVector<QVector<double>> path;
	};

	QString buildScript() const;
	QString buildSolveScript() const;
	QString findCCX() const;
	QString pyPath(const QString& p) const;
	QString format(double v) const;
	void showResult(const QString& text);

	GUI::MainWindow* _mainWindow{};

	QDoubleSpinBox* _riSpin{};
	QDoubleSpinBox* _roSpin{};
	QDoubleSpinBox* _lenSpin{};
	QDoubleSpinBox* _eSpin{};
	QDoubleSpinBox* _nuSpin{};
	QDoubleSpinBox* _pSpin{};

	QLineEdit* _ccxEdit{};
	QPushButton* _ccxBrowseBtn{};
	QSpinBox* _nrSpin{};

	QTabWidget* _tabWidget{};
	QTextEdit* _resultText{};
	ScanCurveWidget* _scanWidget{};

	VerifyResult _lastResult;
};

#endif
