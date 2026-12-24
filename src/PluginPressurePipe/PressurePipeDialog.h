#ifndef PRESSUREPIPEDIALOG_H
#define PRESSUREPIPEDIALOG_H

#include <QDialog>
#include <QString>

class QDoubleSpinBox;
class QSpinBox;
class QLineEdit;
class QPushButton;
class QTextEdit;
class QTabWidget;

namespace GUI { class MainWindow; }

// Beta2（陈子杰 / 成员2）：参数面板与单位制约定。
// 已实现：几何/材料/载荷/求解设置分组、控件范围与默认值、ccx.exe 路径自动探测与浏览、结果页签。
// 尚未实现：几何生成、网格、求解、解析解验证、参数扫描、报告导出（后续 Beta 接入）。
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

private:
	QString findCCX() const;
	void showPending(const QString& feature);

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
};

#endif
