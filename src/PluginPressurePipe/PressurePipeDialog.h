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

// Beta3（曹毅 / 成员3）：参数化圆筒建模、Gmsh 网格划分与网格统计。
// 已实现：Beta2 参数面板 + “生成几何与网格”按钮 + 自动轮询网格节点/单元统计。
// 尚未实现：有限元求解验证、解析解验证、参数扫描、报告导出（后续 Beta 接入）。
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
	QString buildScript() const;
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

	int _meshQueryAttempts = 0;
};

#endif
