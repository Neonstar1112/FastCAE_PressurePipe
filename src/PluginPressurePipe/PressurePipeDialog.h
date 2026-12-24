#ifndef PRESSUREPIPEDIALOG_H
#define PRESSUREPIPEDIALOG_H

#include <QDialog>
#include <QString>
#include <QVector>

class QDoubleSpinBox;
class QSpinBox;
class QLineEdit;
class QPushButton;
class QTextEdit;
class QTabWidget;

namespace GUI { class MainWindow; }

// Beta4（陈默 / 成员4）：CalculiX 求解器集成、FEA 与 Lame 解析解对比验证。
// 已实现：Beta3 建模/网格统计 + “有限元求解并验证” + “解析解验证” + JSON 结果回读。
// 尚未实现：参数扫描曲线、报告导出（Beta5 成员5 后处理）。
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
	void showPending(const QString& feature);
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

	VerifyResult _lastResult;
	QString _resultJsonPath;
	int _meshQueryAttempts = 0;
};

#endif
