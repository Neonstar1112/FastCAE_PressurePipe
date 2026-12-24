#include "PressurePipeDialog.h"

#include "PythonModule/PyAgent.h"

#include <QCoreApplication>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>

PressurePipeDialog::PressurePipeDialog(GUI::MainWindow* m, QWidget* parent)
	: QDialog(parent), _mainWindow(m)
{
	Q_UNUSED(_mainWindow);
	setWindowTitle(tr("压力管道应力分析（Beta3 · 建模与网格）"));
	resize(520, 620);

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

	_tabWidget = new QTabWidget(this);

	_resultText = new QTextEdit(this);
	_resultText->setReadOnly(true);
	_resultText->setPlainText(
		tr("Beta3 已接入“生成几何与网格”（成员 3）。\n\n"
		   "点击“生成几何与网格”后：\n"
		   "  1. 生成外圆柱 Pipe_Outer 与内圆柱 Pipe_Inner；\n"
		   "  2. 布尔差（Cut）得到空心圆筒；\n"
		   "  3. 调用 Gmsh 划分二阶四面体网格；\n"
		   "  4. 自动统计网格组件的节点数与单元数并显示在此处。"));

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

void PressurePipeDialog::onGenerate()
{
	if (_riSpin->value() >= _roSpin->value())
	{
		QMessageBox::warning(this, tr("参数错误"), tr("内半径必须小于外半径。"));
		return;
	}

	const QString code = buildScript();
	Py::PythonAgent::getInstance()->submit(code);

	showResult(tr("已提交几何建模与网格剖分命令，几何体将在图形窗口中显示。\n"
				  "正在等待 Gmsh 网格生成完成并轮询节点/单元数……"));

	_meshQueryAttempts = 0;
	QTimer::singleShot(800, this, &PressurePipeDialog::queryMeshInfo);
}

void PressurePipeDialog::queryMeshInfo()
{
	// 轮询直到网格组件出现（最多约 15 秒），避免固定延时在较慢机器上读到 0。
	++_meshQueryAttempts;

	const QString jsonPath = QDir::temp().filePath(QStringLiteral("fastcae_mesh_info.json"));
	const QString code = QStringLiteral(
		"import json\n"
		"info = {\"kernals\": Mesh.getKernalCount(), \"points\": [], \"cells\": []}\n"
		"for i in range(Mesh.getKernalCount()):\n"
		"    info[\"points\"].append(Mesh.getPointCount(i))\n"
		"    info[\"cells\"].append(Mesh.getCellCount(i))\n"
		"with open(r\"%1\", \"w\", encoding=\"utf-8\") as f:\n"
		"    json.dump(info, f)\n").arg(pyPath(jsonPath));

	Py::PythonAgent::getInstance()->submit(code);

	QFile f(jsonPath);
	int kernals = 0, totalPts = 0, totalCls = 0;
	if (f.open(QIODevice::ReadOnly))
	{
		const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
		f.close();
		if (doc.isObject())
		{
			const QJsonObject o = doc.object();
			kernals = o.value(QStringLiteral("kernals")).toInt();
			for (const QJsonValue& v : o.value(QStringLiteral("points")).toArray())
				totalPts += v.toInt();
			for (const QJsonValue& v : o.value(QStringLiteral("cells")).toArray())
				totalCls += v.toInt();
		}
	}

	if (kernals == 0)
	{
		if (_meshQueryAttempts < 30)
		{
			QTimer::singleShot(500, this, &PressurePipeDialog::queryMeshInfo);
			return;
		}
		showResult(tr("等待网格统计超时：尚未检测到网格组件。\n"
					  "请确认 Gmsh 进程（gmsh.exe）位于 FastCAE 可执行文件同目录且路径中不含空格。"));
		return;
	}

	QString txt = tr("【软件内网格统计】\n\n");
	txt += tr("网格组件数 = %1\n").arg(kernals);
	txt += tr("节点总数 = %1\n").arg(totalPts);
	txt += tr("单元总数 = %1\n\n").arg(totalCls);
	txt += tr("（生成几何与网格后自动统计）");
	showResult(txt);
}

void PressurePipeDialog::onSolve() { showPending(tr("有限元求解并验证")); }
void PressurePipeDialog::onVerify() { showPending(tr("解析解验证")); }
void PressurePipeDialog::onScan() { showPending(tr("参数扫描")); }
void PressurePipeDialog::onReport() { showPending(tr("导出报告")); }

void PressurePipeDialog::showPending(const QString& feature)
{
	QMessageBox::information(
		this, tr("功能待接入"),
		tr("“%1”功能将在后续 Beta 阶段接入。\n当前为 Beta3：几何建模、网格划分与网格统计。").arg(feature));
}

void PressurePipeDialog::onBrowseCCX()
{
	const QString fileName = QFileDialog::getOpenFileName(
		this, tr("选择 CalculiX 求解器"), _ccxEdit->text(),
		tr("可执行文件 (*.exe);;所有文件 (*.*)"));
	if (!fileName.isEmpty())
		_ccxEdit->setText(fileName);
}

QString PressurePipeDialog::buildScript() const
{
	const QString ro = format(_roSpin->value());
	const QString ri = format(_riSpin->value());
	const QString len = format(_lenSpin->value());

	QString code;
	code += "outer = CAD.Cylinder()\n";
	code += "outer.setName(\"Pipe_Outer\")\n";
	code += "outer.setLocation(0, 0, 0)\n";
	code += QString("outer.setRadius(%1)\n").arg(ro);
	code += QString("outer.setLength(%1)\n").arg(len);
	code += "outer.setAxis(0, 0, 1)\n";
	code += "outer.create()\n\n";

	code += "inner = CAD.Cylinder()\n";
	code += "inner.setName(\"Pipe_Inner\")\n";
	code += "inner.setLocation(0, 0, 0)\n";
	code += QString("inner.setRadius(%1)\n").arg(ri);
	code += QString("inner.setLength(%1)\n").arg(len);
	code += "inner.setAxis(0, 0, 1)\n";
	code += "inner.create()\n\n";

	code += "booloperation = CAD.BooLOperation()\n";
	code += "booloperation.setBoolType(\"Cut\")\n";
	code += "booloperation.setIndexOfSolid1InGeo(Geometry.getIDOfGeoometrySet(\"Pipe_Outer\"), 0)\n";
	code += "booloperation.setIndexOfSolid2InGeo(Geometry.getIDOfGeoometrySet(\"Pipe_Inner\"), 0)\n";
	code += "booloperation.create()\n\n";

	code += "gmsher = Mesher.Gmsher()\n";
	code += "gmsher.setDim(3)\n";
	code += "gmsher.appendSolid(Geometry.getIDByIndex(0), 0)\n";
	code += "gmsher.setElementType(\"Tet\")\n";
	code += "gmsher.setElementOrder(2)\n";
	code += "gmsher.setMethod(1)\n";
	code += "gmsher.setSizeFactor(1.0)\n";
	code += "gmsher.setMinSize(2.0)\n";
	code += "gmsher.setMaxSize(8.0)\n";
	code += "gmsher.setMeshID(1)\n";
	code += "gmsher.startGenerationThread()\n";

	return code;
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

QString PressurePipeDialog::pyPath(const QString& p) const
{
	QString s = p;
	s.replace('\\', '/');
	return s;
}

QString PressurePipeDialog::format(double v) const
{
	QString s = QString::number(v, 'f', 6);
	while (s.contains('.') && s.endsWith('0'))
		s.chop(1);
	if (s.endsWith('.'))
		s.chop(1);
	return s;
}

void PressurePipeDialog::showResult(const QString& text)
{
	_resultText->setPlainText(text);
	_tabWidget->setCurrentIndex(0);
}
