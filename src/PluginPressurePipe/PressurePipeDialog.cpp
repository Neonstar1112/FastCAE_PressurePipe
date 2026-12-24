#include "PressurePipeDialog.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTextEdit>
#include <QVBoxLayout>

PressurePipeDialog::PressurePipeDialog(GUI::MainWindow* m, QWidget* parent)
	: QDialog(parent), _mainWindow(m)
{
	Q_UNUSED(_mainWindow);
	setWindowTitle(tr("压力管道应力分析（Beta2 · 参数面板）"));
	resize(520, 620);

	// ---------------- 几何参数 ----------------
	_riSpin = new QDoubleSpinBox(this);
	_riSpin->setRange(1.0, 1.0e6);
	_riSpin->setValue(50.0);
	_riSpin->setDecimals(2);
	_riSpin->setSuffix(QStringLiteral(" mm"));

	_roSpin = new QDoubleSpinBox(this);
	_roSpin->setRange(1.0, 1.0e6);
	_roSpin->setValue(60.0);
	_roSpin->setDecimals(2);
	_roSpin->setSuffix(QStringLiteral(" mm"));

	_lenSpin = new QDoubleSpinBox(this);
	_lenSpin->setRange(1.0, 1.0e6);
	_lenSpin->setValue(300.0);
	_lenSpin->setDecimals(2);
	_lenSpin->setSuffix(QStringLiteral(" mm"));

	auto* geomGroup = new QGroupBox(tr("几何参数"), this);
	auto* geomForm = new QFormLayout(geomGroup);
	geomForm->addRow(tr("内半径 ri"), _riSpin);
	geomForm->addRow(tr("外半径 ro"), _roSpin);
	geomForm->addRow(tr("长度 L"), _lenSpin);

	// ---------------- 材料与载荷 ----------------
	_eSpin = new QDoubleSpinBox(this);
	_eSpin->setRange(1.0, 1.0e12);
	_eSpin->setValue(200000.0);
	_eSpin->setDecimals(0);
	_eSpin->setSuffix(QStringLiteral(" MPa"));

	_nuSpin = new QDoubleSpinBox(this);
	_nuSpin->setRange(0.0, 0.49);
	_nuSpin->setValue(0.30);
	_nuSpin->setDecimals(3);
	_nuSpin->setSingleStep(0.01);

	_pSpin = new QDoubleSpinBox(this);
	_pSpin->setRange(0.0, 1.0e6);
	_pSpin->setValue(10.0);
	_pSpin->setDecimals(2);
	_pSpin->setSuffix(QStringLiteral(" MPa"));

	auto* matGroup = new QGroupBox(tr("材料与载荷"), this);
	auto* matForm = new QFormLayout(matGroup);
	matForm->addRow(tr("弹性模量 E"), _eSpin);
	matForm->addRow(tr("泊松比 ν"), _nuSpin);
	matForm->addRow(tr("内压 p"), _pSpin);

	// ---------------- 求解设置 ----------------
	_ccxEdit = new QLineEdit(this);
	_ccxEdit->setText(findCCX());
	_ccxEdit->setPlaceholderText(tr("CalculiX 求解器 ccx.exe 路径"));

	_ccxBrowseBtn = new QPushButton(tr("浏览..."), this);
	connect(_ccxBrowseBtn, &QPushButton::clicked, this, &PressurePipeDialog::onBrowseCCX);

	_nrSpin = new QSpinBox(this);
	_nrSpin->setRange(2, 20);
	_nrSpin->setValue(8);
	_nrSpin->setSuffix(tr(" 层"));

	auto* ccxRow = new QHBoxLayout;
	ccxRow->addWidget(_ccxEdit, 1);
	ccxRow->addWidget(_ccxBrowseBtn);

	auto* solverGroup = new QGroupBox(tr("求解设置"), this);
	auto* solverForm = new QFormLayout(solverGroup);
	solverForm->addRow(tr("求解器 ccx.exe"), ccxRow);
	solverForm->addRow(tr("壁厚方向单元数"), _nrSpin);

	// ---------------- 按钮区 ----------------
	auto* genBtn = new QPushButton(tr("生成几何与网格"), this);
	auto* solveBtn = new QPushButton(tr("有限元求解并验证"), this);
	auto* verBtn = new QPushButton(tr("解析解验证"), this);
	auto* scanBtn = new QPushButton(tr("参数扫描"), this);
	auto* reportBtn = new QPushButton(tr("导出报告"), this);
	auto* closeBtn = new QPushButton(tr("关闭"), this);

	connect(genBtn, &QPushButton::clicked, this, &PressurePipeDialog::onGenerate);
	connect(solveBtn, &QPushButton::clicked, this, &PressurePipeDialog::onSolve);
	connect(verBtn, &QPushButton::clicked, this, &PressurePipeDialog::onVerify);
	connect(scanBtn, &QPushButton::clicked, this, &PressurePipeDialog::onScan);
	connect(reportBtn, &QPushButton::clicked, this, &PressurePipeDialog::onReport);
	connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);

	auto* btnRow1 = new QHBoxLayout;
	btnRow1->addWidget(genBtn);
	btnRow1->addWidget(solveBtn);
	btnRow1->addWidget(verBtn);

	auto* btnRow2 = new QHBoxLayout;
	btnRow2->addWidget(scanBtn);
	btnRow2->addWidget(reportBtn);
	btnRow2->addStretch();
	btnRow2->addWidget(closeBtn);

	// ---------------- 结果页签 ----------------
	_tabWidget = new QTabWidget(this);

	_resultText = new QTextEdit(this);
	_resultText->setReadOnly(true);
	_resultText->setPlainText(
		tr("参数面板已就绪（Beta2）。\n\n"
		   "单位制约定：长度 mm，弹性模量与内压 MPa，应力 MPa（N/mm²）。\n"
		   "下一阶段（Beta3）将接入参数化建模、Gmsh 网格划分与网格统计。"));

	auto* scanPlaceholder = new QLabel(
		tr("参数扫描曲线将在后续 Beta 阶段接入（成员 5 后处理模块）。"), this);
	scanPlaceholder->setAlignment(Qt::AlignCenter);
	scanPlaceholder->setWordWrap(true);

	_tabWidget->addTab(_resultText, tr("验证结果"));
	_tabWidget->addTab(scanPlaceholder, tr("参数扫描"));

	auto* unitHint = new QLabel(tr("单位制约定：长度 mm，弹性模量与内压 MPa，应力 MPa（N/mm²）"), this);
	unitHint->setStyleSheet(QStringLiteral("color: #555;"));

	auto* mainLayout = new QVBoxLayout(this);
	mainLayout->addWidget(unitHint);
	mainLayout->addWidget(geomGroup);
	mainLayout->addWidget(matGroup);
	mainLayout->addWidget(solverGroup);
	mainLayout->addLayout(btnRow1);
	mainLayout->addLayout(btnRow2);
	mainLayout->addWidget(_tabWidget, 1);
}

PressurePipeDialog::~PressurePipeDialog() = default;

void PressurePipeDialog::showPending(const QString& feature)
{
	QMessageBox::information(
		this, tr("功能待接入"),
		tr("“%1”功能将在后续 Beta 阶段接入。\n当前为 Beta2：总体设计与参数面板。").arg(feature));
}

void PressurePipeDialog::onGenerate() { showPending(tr("生成几何与网格")); }
void PressurePipeDialog::onSolve() { showPending(tr("有限元求解并验证")); }
void PressurePipeDialog::onVerify() { showPending(tr("解析解验证")); }
void PressurePipeDialog::onScan() { showPending(tr("参数扫描")); }
void PressurePipeDialog::onReport() { showPending(tr("导出报告")); }

void PressurePipeDialog::onBrowseCCX()
{
	const QString fileName = QFileDialog::getOpenFileName(
		this, tr("选择 CalculiX 求解器"), _ccxEdit->text(),
		tr("可执行文件 (*.exe);;所有文件 (*.*)"));
	if (!fileName.isEmpty())
		_ccxEdit->setText(fileName);
}

QString PressurePipeDialog::findCCX() const
{
	QString dir = QCoreApplication::applicationDirPath();
	for (int i = 0; i < 6; ++i)
	{
		const QString p1 = dir + QStringLiteral("/pressure_pipe/bin/ccx.exe");
		if (QFile::exists(p1))
			return QDir::toNativeSeparators(p1);
		const QString p2 = dir + QStringLiteral("/bin/ccx.exe");
		if (QFile::exists(p2))
			return QDir::toNativeSeparators(p2);
		QDir d(dir);
		if (!d.cdUp())
			break;
		dir = d.absolutePath();
	}
	return QString();
}
